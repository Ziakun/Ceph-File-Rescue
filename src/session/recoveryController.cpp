#include "recoveryController.h"
#include "failure.h"
#include "ui/uiText.h"

#include <QJsonArray>
#include <QSettings>

RecoveryController::RecoveryController(QObject* parent)
    : QObject(parent), fileModel(this), fileFilter(&fileModel), worker(this)
{
    QSettings settings;

    values = {
        {"busy", false},
        {"connected", false},
        {"opened", false},
        {"mounted", false},
        {"stage", "status/ready"},
        {"error", ""},
        {"progress", -1.0},
        {"profileName", settings.value("profileName", UiText::instance().text("connection/defaultProfile"))},
        {"configuration", settings.value("configuration", "/etc/ceph/ceph.conf")},
        {"identity", settings.value("identity", "client.rescue")},
        {"profiles", settings.value("profiles", QVariantList{})},
        {"poolIndex", -1},
        {"imageIndex", -1},
        {"snapshotIndex", -1},
        {"filesystemIndex", -1},
        {"path", "/"},
        {"canBack", false},
        {"output", ""},
        {"selected", QVariantMap{}}};
    connect(&worker, &WorkerClient::responseReceived, this, &RecoveryController::handleResponse);
    connect(&worker, &WorkerClient::failed, this,
            [this](const QString& key)
            {
                output.discard();
                invalidate();
                fail(key);
            });
    connect(&worker, &WorkerClient::progressReceived, this,
            [this](quint64 current, quint64 total)
            {
                values["progress"] =
                    total > 0 ? qBound(0.0, static_cast<double>(current) / total, 1.0) : -1.0;
                values["transferred"] = QString::number(current);
                values["total"] = QString::number(total);
                publish();
            });
}

RecoveryController::~RecoveryController()
{
    stopWorker();
}

QVariantMap RecoveryController::state() const
{
    return values;
}

QObject* RecoveryController::files()
{
    return &fileFilter;
}

void RecoveryController::publish()
{
    emit stateChanged();
}

void RecoveryController::send(QJsonObject request, const QString& stage)
{
    if (values["busy"].toBool())
        return;

    pending = std::move(request);
    values["busy"] = true;
    values["error"] = "";
    values["stage"] = stage;
    values["progress"] = -1.0;
    const int timeoutMilliseconds = pending["action"] == "open"       ? 180000
                                    : pending["action"] == "download" ? 0
                                                                      : 60000;

    try
    {
        worker.request(pending, timeoutMilliseconds);
    }
    catch (const Failure& error)
    {
        stopWorker();
        invalidate();
        fail(QString::fromLatin1(error.what()), error.code);
    }
    publish();
}

void RecoveryController::fail(const QString& key, int errorNumber)
{
    values["busy"] = false;
    values["progress"] = -1.0;
    values["error"] = UiText::instance().text("errors/" + key);
    if (errorNumber)
        values["error"] =
            values["error"].toString() + UiText::instance().format("errors/code", {errorNumber});
    values["stage"] = "status/failed";
    output.discard();
    publish();
}

void RecoveryController::invalidate()
{
    values["opened"] = false;
    values["mounted"] = false;
    values["connected"] = false;
    values["filesystems"] = QVariantList{};
    source = {};
    clearFiles();
}

void RecoveryController::stopWorker()
{
    worker.stop();
    output.discard();
}

void RecoveryController::clearFiles()
{
    fileModel.replace({});
    values["selected"] = QVariantMap{};
    values["preview"] = "";
    values["previewNote"] = "";
    history.clear();
    values["canBack"] = false;
}
