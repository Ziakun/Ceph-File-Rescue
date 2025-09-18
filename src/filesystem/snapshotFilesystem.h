#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <functional>
#include <guestfs.h>
#include <memory>

class SnapshotFilesystem final
{
public:
    using Progress = std::function<void(uint64_t, uint64_t)>;
    explicit SnapshotFilesystem(Progress progress);
    QJsonArray open(const QByteArray& transport, const QByteArray& userId);
    void mount(const QByteArray& device);
    QJsonArray list(const QByteArray& path);
    QJsonObject preview(const QByteArray& path);
    QJsonObject download(const QByteArray& path, const QByteArray& destination);
    void close();

private:
    void check(int result, const char* key) const;
    void requireMounted() const;
    static void eventCallback(guestfs_h*, void* opaque, uint64_t, int, int, const char*, size_t,
                              const uint64_t* values, size_t count);

    std::unique_ptr<guestfs_h, decltype(&guestfs_close)> handle{nullptr, guestfs_close};
    Progress progress;
    QJsonArray filesystems;
    bool isMounted = false;
};
