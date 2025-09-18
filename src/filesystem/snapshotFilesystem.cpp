#include "snapshotFilesystem.h"
#include "ceph/cephClient.h"
#include "session/failure.h"

#include <QDateTime>
#include <QTimeZone>
#include <QStringDecoder>
#include <cstdlib>
#include <sys/stat.h>
#include <vector>

namespace
{
using Stat = std::unique_ptr<struct guestfs_statns, decltype(&guestfs_free_statns)>;

void freeStrings(char** strings)
{
    for (size_t index = 0; strings[index]; ++index)
        std::free(strings[index]);
    std::free(strings);
}

Stat regularFile(guestfs_h* handle, const QByteArray& path)
{
    Stat information(guestfs_lstatns(handle, path.constData()), guestfs_free_statns);

    if (!information)
        throw Failure("fileUnreadable", guestfs_last_errno(handle));
    if (!S_ISREG(information->st_mode))
        throw Failure("regularOnly");

    return information;
}
} // namespace

SnapshotFilesystem::SnapshotFilesystem(Progress progress) : progress(std::move(progress))
{
}

void SnapshotFilesystem::check(int result, const char* key) const
{
    if (result < 0)
        throw Failure(key, guestfs_last_errno(handle.get()));
}

void SnapshotFilesystem::close()
{
    handle.reset();
    filesystems = {};
    isMounted = false;
}

void SnapshotFilesystem::eventCallback(guestfs_h*, void* opaque, uint64_t, int, int, const char*, size_t,
                                       const uint64_t* values, size_t count)
{
    if (count >= 4)
        static_cast<SnapshotFilesystem*>(opaque)->progress(values[2], values[3]);
}

QJsonArray SnapshotFilesystem::open(const QByteArray& transport, const QByteArray& userId)
{
    close();
    handle.reset(guestfs_create_flags(GUESTFS_CREATE_NO_ENVIRONMENT));
    if (!handle)
        throw Failure("applianceMissing");

    guestfs_set_error_handler(handle.get(), nullptr, nullptr);
    check(guestfs_set_trace(handle.get(), 0), "applianceFailed");
    check(guestfs_set_verbose(handle.get(), 0), "applianceFailed");
    check(guestfs_set_backend(handle.get(), "direct"), "applianceFailed");
    check(guestfs_set_network(handle.get(), 0), "applianceFailed");
    check(guestfs_set_pgroup(handle.get(), 0), "applianceFailed");
    // Host QEMU accesses RBD. The guest appliance needs no network access.
    check(guestfs_set_tmpdir(handle.get(), qgetenv("LIBGUESTFS_TMPDIR").constData()), "applianceFailed");
    check(guestfs_set_memsize(handle.get(), 768), "applianceFailed");
    check(guestfs_set_event_callback(handle.get(), eventCallback, GUESTFS_EVENT_PROGRESS, 0, this),
          "applianceFailed");
    check(guestfs_add_drive_opts(handle.get(), transport.constData(), GUESTFS_ADD_DRIVE_OPTS_PROTOCOL, "rbd",
                                 GUESTFS_ADD_DRIVE_OPTS_FORMAT, "raw", GUESTFS_ADD_DRIVE_OPTS_READONLY, 1,
                                 GUESTFS_ADD_DRIVE_OPTS_USERNAME, userId.constData(), -1),
          "sourceOpenFailed");
    check(guestfs_launch(handle.get()), "sourceOpenFailed");

    char** detected = guestfs_list_filesystems(handle.get());

    if (!detected)
        throw Failure("filesystemDiscovery", guestfs_last_errno(handle.get()));
    std::unique_ptr<char*, decltype(&freeStrings)> result(detected, freeStrings);

    for (size_t index = 0; detected[index] && detected[index + 1]; index += 2)
    {
        QJsonObject entry = namedObject(detected[index]);
        const QByteArray type(detected[index + 1]);
        std::unique_ptr<char, decltype(&std::free)> label(guestfs_vfs_label(handle.get(), detected[index]),
                                                          std::free);

        entry["type"] = QString::fromUtf8(type);
        entry["label"] = label ? QString::fromUtf8(label.get()) : QString{};
        entry["supported"] = type == "ext4";
        filesystems.append(entry);
    }

    return filesystems;
}

void SnapshotFilesystem::mount(const QByteArray& device)
{
    bool supported = false;

    for (const auto& entry : filesystems)
    {
        const QJsonObject filesystem = entry.toObject();

        if (rawName(filesystem, "raw") == device && filesystem["supported"].toBool())
            supported = true;
    }
    if (!supported)
        throw Failure("filesystemUnsupported");
    if (isMounted)
        check(guestfs_umount_all(handle.get()), "mountFailed");
    isMounted = false;
    // noload avoids ext4 journal replay; read-only alone can replay a journal.
    check(guestfs_mount_options(handle.get(), "ro,noload", device.constData(), "/"), "mountFailed");
    isMounted = true;
}

void SnapshotFilesystem::requireMounted() const
{
    if (!isMounted)
        throw Failure("notMounted");
}

QJsonArray SnapshotFilesystem::list(const QByteArray& path)
{
    requireMounted();

    std::unique_ptr<guestfs_dirent_list, decltype(&guestfs_free_dirent_list)> directory(
        guestfs_readdir(handle.get(), path.constData()), guestfs_free_dirent_list);

    if (!directory)
        throw Failure("directoryFailed", guestfs_last_errno(handle.get()));

    QJsonArray entries;
    constexpr size_t batchSize = 256;

    for (size_t start = 0; start < directory->len; start += batchSize)
    {
        const size_t end = std::min(start + batchSize, static_cast<size_t>(directory->len));
        std::vector<char*> names;

        for (size_t index = start; index < end; ++index)
            names.push_back(directory->val[index].name);
        names.push_back(nullptr);

        std::unique_ptr<guestfs_statns_list, decltype(&guestfs_free_statns_list)> metadata(
            guestfs_lstatnslist(handle.get(), path.constData(), names.data()), guestfs_free_statns_list);

        if (!metadata || metadata->len != end - start)
            throw Failure("directoryFailed", guestfs_last_errno(handle.get()));

        for (size_t index = start; index < end; ++index)
        {
            const QByteArray name(directory->val[index].name);
            const auto& information = metadata->val[index - start];

            if (name == "." || name == "..")
                continue;

            const QByteArray fullPath = (path == "/" ? path : path + '/') + name;
            QJsonObject entry = namedObject(name);

            entry["path"] = QString::fromLatin1(fullPath.toBase64());
            entry["size"] = QString::number(information.st_size);
            entry["modified"] = information.st_ino >= 0
                                    ? QDateTime::fromSecsSinceEpoch(information.st_mtime_sec, QTimeZone::UTC)
                                          .toString(Qt::ISODate)
                                    : QString{};
            entry["type"] = information.st_ino < 0         ? "unreadable"
                            : S_ISDIR(information.st_mode) ? "directory"
                            : S_ISREG(information.st_mode) ? "file"
                            : S_ISLNK(information.st_mode) ? "symlink"
                                                           : "special";
            entries.append(entry);
        }
    }

    return entries;
}

QJsonObject SnapshotFilesystem::preview(const QByteArray& path)
{
    requireMounted();

    const auto information = regularFile(handle.get(), path);
    constexpr int previewLimit = 64 * 1024;
    size_t size = 0;
    std::unique_ptr<char, decltype(&std::free)> bytes(
        guestfs_pread(handle.get(), path.constData(), previewLimit, 0, &size), std::free);

    if (!bytes)
        throw Failure("previewFailed", guestfs_last_errno(handle.get()));

    QStringDecoder decoder(QStringDecoder::Utf8);
    const QString text = decoder(QByteArrayView(bytes.get(), size));
    bool binary = decoder.hasError();

    for (size_t index = 0; index < size; ++index)
    {
        const unsigned char value = bytes.get()[index];

        if (value < 32 && value != '\n' && value != '\r' && value != '\t')
            binary = true;
    }

    return {{"text", binary ? QString{} : text},
            {"binary", binary},
            {"truncated", information->st_size > previewLimit}};
}

QJsonObject SnapshotFilesystem::download(const QByteArray& path, const QByteArray& destination)
{
    requireMounted();

    const auto information = regularFile(handle.get(), path);

    check(guestfs_download(handle.get(), path.constData(), destination.constData()), "downloadFailed");

    return {{"size", QString::number(information->st_size)},
            {"modified", QString::number(information->st_mtime_sec)}};
}
