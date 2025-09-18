#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <rados/librados.h>
#include <rbd/librbd.h>

class CephClient final
{
public:
    CephClient() = default;
    ~CephClient();
    CephClient(const CephClient&) = delete;
    CephClient& operator=(const CephClient&) = delete;

    QJsonArray connectCluster(const QJsonObject& profile);
    QJsonArray images(const QByteArray& pool);
    QJsonArray snapshots(const QByteArray& image);
    QJsonObject resolve(const QJsonObject& source);
    void verify(const QJsonObject& expected);
    void validateDiskContents(const QJsonObject& source);
    QByteArray transport(const QJsonObject& source) const;
    QByteArray userId() const;

private:
    void openPool(const QByteArray& pool);
    void openImage(const QByteArray& name);
    void closeImage();
    void close();

    rados_t cluster = nullptr;
    rados_ioctx_t poolContext = nullptr;
    rbd_image_t image = nullptr;
    QByteArray currentPool;
    QByteArray currentImage;
    QByteArray configuration;
    QByteArray identity;
    QString fsid;
};

QByteArray rawName(const QJsonObject& object, const char* field);
QJsonObject namedObject(const QByteArray& name);
