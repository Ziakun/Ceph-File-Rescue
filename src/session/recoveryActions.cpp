#include "recoveryController.h"
#include "failure.h"
#include "ui/uiText.h"

#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QSettings>

void RecoveryController::connectProfile(const QString& name, const QString& configuration,
                                        const QString& identity)
{
    if (values["busy"].toBool())
        return;
    stopWorker();
    invalidate();
    values["profileName"] = name;
    values["configuration"] = configuration;
    values["identity"] = identity;
    values["poolIndex"] = -1;
    values["imageIndex"] = -1;
    values["snapshotIndex"] = -1;
    values["pools"] = QVariantList{};
    values["images"] = QVariantList{};
    values["snapshots"] = QVariantList{};

    QVariantList profiles = values["profiles"].toList();
    const QVariantMap profile{{"name", name}, {"configuration", configuration}, {"identity", identity}};
    bool updated = false;

    for (QVariant& existing : profiles)
    {
        if (existing.toMap()["name"] == name)
        {
            existing = profile;
            updated = true;
            break;
        }
    }
    if (!updated)
        profiles.append(profile);
    values["profiles"] = profiles;

    QSettings settings;

    for (const auto& key : {"profileName", "configuration", "identity", "profiles"})
        settings.setValue(key, values[key]);
    send({{"action", "connect"}, {"profile", QJsonObject::fromVariantMap(profile)}}, "status/connecting");
}

void RecoveryController::loadProfile(int index)
{
    const QVariantList profiles = values["profiles"].toList();

    if (values["busy"].toBool() || index < 0 || index >= profiles.size())
        return;
    stopWorker();
    invalidate();
    const QVariantMap profile = profiles[index].toMap();

    values["profileName"] = profile["name"];
    values["configuration"] = profile["configuration"];
    values["identity"] = profile["identity"];
    publish();
}

void RecoveryController::selectPool(int index)
{
    const QVariantList pools = values["pools"].toList();

    if (values["busy"].toBool() || values["opened"].toBool() || index < 0 || index >= pools.size())
        return;
    values["poolIndex"] = index;
    values["imageIndex"] = -1;
    values["snapshotIndex"] = -1;
    values["images"] = QVariantList{};
    values["snapshots"] = QVariantList{};
    send({{"action", "images"}, {"pool", pools[index].toMap()["raw"].toString()}}, "status/images");
}

void RecoveryController::selectImage(int index)
{
    const QVariantList images = values["images"].toList();

    if (values["busy"].toBool() || values["opened"].toBool() || index < 0 || index >= images.size())
        return;
    values["imageIndex"] = index;
    values["snapshotIndex"] = -1;
    values["snapshots"] = QVariantList{};
    send({{"action", "snapshots"}, {"image", images[index].toMap()["raw"].toString()}}, "status/snapshots");
}

void RecoveryController::selectSnapshot(int index)
{
    if (values["busy"].toBool() || values["opened"].toBool())
        return;
    values["snapshotIndex"] = index;
    publish();
}

void RecoveryController::openSnapshot()
{
    const QVariantList snapshots = values["snapshots"].toList();
    const int index = values["snapshotIndex"].toInt();

    if (values["busy"].toBool() || index < 0 || index >= snapshots.size())
        return;
    source = QJsonObject::fromVariantMap(snapshots[index].toMap()["source"].toMap());
    clearFiles();
    send({{"action", "open"}, {"source", source}}, "status/opening");
}

void RecoveryController::mountFilesystem(int index)
{
    const QVariantList filesystems = values["filesystems"].toList();

    if (values["busy"].toBool() || index < 0 || index >= filesystems.size())
        return;
    values["filesystemIndex"] = index;
    values["mounted"] = false;
    clearFiles();
    requestedPath = "/";
    send({{"action", "mount"}, {"device", filesystems[index].toMap()["raw"].toString()}}, "status/mounting");
}

void RecoveryController::navigateRaw(const QByteArray& path, bool fromHistory)
{
    if (values["busy"].toBool() || !values["mounted"].toBool())
        return;
    requestedPath = path;
    navigatingBack = fromHistory;
    send({{"action", "list"}, {"path", QString::fromLatin1(path.toBase64())}}, "status/listing");
}

void RecoveryController::navigate(const QString& path)
{
    navigateRaw(path == values["path"].toString() ? currentPath : path.toUtf8());
}

void RecoveryController::up()
{
    QByteArray path = currentPath;

    while (path.size() > 1 && path.endsWith('/'))
        path.chop(1);
    const qsizetype separator = path.lastIndexOf('/');

    navigateRaw(separator > 0 ? path.left(separator) : QByteArray("/"));
}

void RecoveryController::back()
{
    if (!history.isEmpty())
        navigateRaw(history.last(), true);
}

void RecoveryController::selectFile(int row)
{
    if (values["busy"].toBool())
        return;
    values["selected"] = fileFilter.get(row);
    values["preview"] = "";
    values["previewNote"] = "";
    const QVariantMap selected = values["selected"].toMap();

    if (selected["type"] == "file")
        send({{"action", "preview"}, {"path", selected["path"].toString()}}, "status/previewing");
    else
        publish();
}

void RecoveryController::activateFile(int row)
{
    const QVariantMap selected = fileFilter.get(row);

    if (selected["type"] == "directory")
        navigateRaw(QByteArray::fromBase64(selected["path"].toString().toLatin1()));
    else
        selectFile(row);
}

void RecoveryController::setFilter(const QString& text)
{
    fileFilter.setFilter(text);
}

void RecoveryController::save(const QUrl& destination, bool replace)
{
    const QVariantMap selected = values["selected"].toMap();

    if (values["busy"].toBool() || selected["type"] != "file" || !destination.isLocalFile())
        return;
    try
    {
        if (!replace && output.needsReplacement(destination.toLocalFile()))
        {
            emit replacementRequested(destination);
            return;
        }
        output.begin(destination.toLocalFile(), replace);
        values["output"] = "";
        send({{"action", "download"},
              {"path", selected["path"].toString()},
              {"output", output.descriptorPath()}},
             "status/saving");
    }
    catch (const Failure& error)
    {
        fail(QString::fromLatin1(error.what()), error.code);
    }
}

void RecoveryController::cancel()
{
    stopWorker();
    invalidate();
    values["busy"] = false;
    values["error"] = "";
    values["stage"] = "status/cancelled";
    values["progress"] = -1.0;
    publish();
}

void RecoveryController::closeSession()
{
    cancel();
    values["stage"] = "status/closed";
    publish();
}

void RecoveryController::revealOutput()
{
    const QString path = values["output"].toString();

    if (!path.isEmpty())
        QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(path).absolutePath()));
}
