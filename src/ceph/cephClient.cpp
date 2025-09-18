#include "cephClient.h"
#include "session/failure.h"

#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QTimeZone>
#include <QScopeGuard>
#include <algorithm>
#include <vector>

namespace
{
QByteArray escapeRbd(const QByteArray& input)
{
    QByteArray output;

    for (const char character : input)
    {
        if (character == '\0' || static_cast<unsigned char>(character) < 32)
            throw Failure("sourceEncoding");
        if (QByteArray("\\/:@=;").contains(character))
            output += '\\';
        output += character;
    }

    return output;
}
} // namespace

QByteArray rawName(const QJsonObject& object, const char* field)
{
    return QByteArray::fromBase64(object.value(QLatin1String(field)).toString().toLatin1());
}

QJsonObject namedObject(const QByteArray& name)
{
    return {{"name", QString::fromUtf8(name)}, {"raw", QString::fromLatin1(name.toBase64())}};
}

CephClient::~CephClient()
{
    close();
}

void CephClient::closeImage()
{
    if (image)
        rbd_close(image);
    image = nullptr;
    currentImage.clear();
}

void CephClient::close()
{
    closeImage();
    if (poolContext)
        rados_ioctx_destroy(poolContext);
    poolContext = nullptr;
    currentPool.clear();
    if (cluster)
        rados_shutdown(cluster);
    cluster = nullptr;
}

QJsonArray CephClient::connectCluster(const QJsonObject& profile)
{
    close();
    configuration = QFile::encodeName(QFileInfo(profile["configuration"].toString()).absoluteFilePath());
    identity = profile["identity"].toString().toUtf8();

    if (!QFileInfo::exists(QString::fromLocal8Bit(configuration)))
        throw Failure("configurationMissing");
    if (!QRegularExpression(QStringLiteral("^client\\.[A-Za-z0-9_.-]+$"))
             .match(QString::fromUtf8(identity))
             .hasMatch())
        throw Failure("identityInvalid");

    requireResult(rados_create2(&cluster, nullptr, identity.constData(), 0), "connectFailed");
    requireResult(rados_conf_read_file(cluster, configuration.constData()), "configurationInvalid");
    // Native discovery and QEMU both read this exact config/keyring and identity.
    requireResult(rados_conf_set(cluster, "rados_mon_op_timeout", "15"), "configurationInvalid");
    requireResult(rados_conf_set(cluster, "rados_osd_op_timeout", "30"), "configurationInvalid");
    requireResult(rados_conf_set(cluster, "log_to_stderr", "false"), "configurationInvalid");
    requireResult(rados_conf_set(cluster, "log_file", "/dev/null"), "configurationInvalid");
    requireResult(rados_conf_set(cluster, "admin_socket", ""), "configurationInvalid");
    requireResult(rados_connect(cluster), "connectFailed");

    char fsidBuffer[64]{};

    requireResult(rados_cluster_fsid(cluster, fsidBuffer, sizeof(fsidBuffer)), "connectFailed");
    fsid = QString::fromLatin1(fsidBuffer);

    int required = rados_pool_list(cluster, nullptr, 0);

    requireResult(required, "poolsFailed");
    std::vector<char> names(static_cast<size_t>(required));
    int result = rados_pool_list(cluster, names.data(), names.size());

    requireResult(result, "poolsFailed");
    if (result > required)
        throw Failure("selectionChanged");

    QJsonArray pools;

    for (int position = 0; position < result && names[position];)
    {
        const QByteArray name(names.data() + position);

        pools.append(namedObject(name));
        position += name.size() + 1;
    }

    return pools;
}

void CephClient::openPool(const QByteArray& pool)
{
    if (!cluster)
        throw Failure("notConnected");
    if (poolContext && pool == currentPool)
        return;

    closeImage();
    if (poolContext)
        rados_ioctx_destroy(poolContext);
    poolContext = nullptr;
    requireResult(rados_ioctx_create(cluster, pool.constData(), &poolContext), "poolFailed");
    rados_ioctx_set_namespace(poolContext, "");
    currentPool = pool;
}

QJsonArray CephClient::images(const QByteArray& pool)
{
    openPool(pool);

    size_t count = 0;
    int result = rbd_list2(poolContext, nullptr, &count);

    if (result != -ERANGE)
        requireResult(result, "imagesFailed");

    std::vector<rbd_image_spec_t> specifications(count);
    result = rbd_list2(poolContext, specifications.data(), &count);
    requireResult(result, "imagesFailed");
    const auto cleanup = qScopeGuard(
        [&]
        {
            rbd_image_spec_list_cleanup(specifications.data(), count);
        });

    QJsonArray entries;

    for (size_t index = 0; index < count; ++index)
        entries.append(namedObject(specifications[index].name));

    return entries;
}

void CephClient::openImage(const QByteArray& name)
{
    closeImage();
    requireResult(rbd_open_read_only(poolContext, name.constData(), &image, nullptr), "imageFailed");

    uint8_t oldFormat = 0;

    requireResult(rbd_get_old_format(image, &oldFormat), "imageFailed");
    if (oldFormat)
        throw Failure("formatUnsupported");
    currentImage = name;
}

QJsonArray CephClient::snapshots(const QByteArray& name)
{
    openImage(name);

    int count = 0;
    int result = rbd_snap_list(image, nullptr, &count);

    if (result != -ERANGE)
        requireResult(result, "snapshotsFailed");
    std::vector<rbd_snap_info_t> information(static_cast<size_t>(count));
    result = rbd_snap_list(image, information.data(), &count);
    requireResult(result, "snapshotsFailed");
    const auto cleanup = qScopeGuard(
        [&]
        {
            if (!information.empty())
                rbd_snap_list_end(information.data());
        });

    QJsonArray snapshots;

    for (int index = 0; index < result; ++index)
    {
        const auto& snapshot = information[index];
        rbd_snap_namespace_type_t namespaceType;

        requireResult(rbd_snap_get_namespace_type(image, snapshot.id, &namespaceType), "snapshotsFailed");
        if (namespaceType != RBD_SNAP_NAMESPACE_TYPE_USER)
            continue;

        QJsonObject source{{"pool", QString::fromLatin1(currentPool.toBase64())},
                           {"image", QString::fromLatin1(name.toBase64())},
                           {"snapshot", QString::fromLatin1(QByteArray(snapshot.name).toBase64())}};
        QJsonObject entry = namedObject(snapshot.name);
        timespec timestamp{};

        if (rbd_snap_get_timestamp(image, snapshot.id, &timestamp) == 0)
            entry["timestamp"] =
                QDateTime::fromSecsSinceEpoch(timestamp.tv_sec, QTimeZone::UTC).toString(Qt::ISODate);
        entry["source"] = resolve(source);
        snapshots.append(entry);
    }

    return snapshots;
}

QJsonObject CephClient::resolve(const QJsonObject& source)
{
    const QByteArray pool = rawName(source, "pool");
    const QByteArray name = rawName(source, "image");
    const QByteArray snapshot = rawName(source, "snapshot");

    if (pool.isEmpty() || name.isEmpty() || snapshot.isEmpty() || !source["namespace"].toString().isEmpty())
        throw Failure("namespaceUnsupported");
    openPool(pool);
    if (!image || currentImage != name)
        openImage(name);

    char imageId[512]{};
    uint64_t snapshotId = 0;

    requireResult(rbd_get_id(image, imageId, sizeof(imageId)), "imageFailed");
    requireResult(rbd_snap_get_id(image, snapshot.constData(), &snapshotId), "snapshotMissing");
    QJsonObject resolved = source;

    resolved["fsid"] = fsid;
    resolved["poolId"] = QString::number(rados_ioctx_get_id(poolContext));
    resolved["imageId"] = QString::fromLatin1(imageId);
    resolved["snapshotId"] = QString::number(snapshotId);

    return resolved;
}

void CephClient::verify(const QJsonObject& expected)
{
    // Reopen by name: a cached handle can survive deletion/rename of its directory entry.
    closeImage();
    if (poolContext)
        rados_ioctx_destroy(poolContext);
    poolContext = nullptr;
    const QJsonObject actual = resolve(expected);

    for (const auto& key : {"fsid", "poolId", "imageId", "snapshotId"})
    {
        if (actual[key] != expected[key])
            throw Failure("selectionChanged");
    }
}

QByteArray CephClient::userId() const
{
    return identity.mid(7);
}

void CephClient::validateDiskContents(const QJsonObject& source)
{
    rbd_image_t snapshotImage = nullptr;
    const QByteArray name = rawName(source, "image");
    const QByteArray snapshot = rawName(source, "snapshot");

    requireResult(rbd_open_read_only(poolContext, name.constData(), &snapshotImage, snapshot.constData()),
                  "snapshotMissing");
    const auto cleanup = qScopeGuard(
        [&]
        {
            rbd_close(snapshotImage);
        });
    char header[4]{};
    const int count = rbd_read(snapshotImage, 0, sizeof(header), header);

    requireResult(count, "sourceOpenFailed");
    if (QByteArrayView(header, count) == QByteArrayView("QFI\xfb", 4))
        throw Failure("containerUnsupported");
}

QByteArray CephClient::transport(const QJsonObject& source) const
{
    return escapeRbd(rawName(source, "pool")) + '/' + escapeRbd(rawName(source, "image")) + '@' +
           escapeRbd(rawName(source, "snapshot")) + ":conf=" + escapeRbd(configuration) +
           ":log_to_stderr=false:log_file=/dev/"
           "null:admin_socket=:rados_mon_op_timeout=15:rados_osd_op_timeout=30";
}
