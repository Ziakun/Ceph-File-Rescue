#include "workerClient.h"
#include "failure.h"

#include <QCoreApplication>
#include <QDir>
#include <QJsonDocument>
#include <QProcessEnvironment>
#include <csignal>

WorkerClient::WorkerClient(QObject* parent) : QObject(parent)
{
    timeout.setSingleShot(true);
    connect(&timeout, &QTimer::timeout, this,
            [this]
            {
                reportFailure("timeout");
            });
    connect(&process, &QProcess::started, this,
            [this]
            {
                processGroup = process.processId();
                if (!stopping)
                    process.write(QJsonDocument(pending).toJson(QJsonDocument::Compact) + '\n');
            });
    connect(&process, &QProcess::readyReadStandardOutput, this, &WorkerClient::readResponses);
    connect(&process, &QProcess::errorOccurred, this,
            [this](QProcess::ProcessError error)
            {
                if (!stopping && error == QProcess::FailedToStart)
                    reportFailure("workerFailed");
            });
    connect(&process, &QProcess::finished, this,
            [this](int, QProcess::ExitStatus)
            {
                if (processGroup > 0)
                    kill(-processGroup, SIGKILL);
                processGroup = 0;
                temporaryDirectory.reset();
                if (!stopping)
                    reportFailure("workerFailed");
            });
}

WorkerClient::~WorkerClient()
{
    stop();
}

void WorkerClient::start()
{
    temporaryDirectory = std::make_unique<QTemporaryDir>(QDir::tempPath() + "/cephFileRescue-XXXXXX");
    if (!temporaryDirectory->isValid())
        throw Failure("temporaryFailed");

    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();

    for (const QString& name : environment.keys())
    {
        if (name.startsWith("CEPH_") || name.startsWith("LIBGUESTFS_"))
            environment.remove(name);
    }
    environment.insert("LIBGUESTFS_TMPDIR", temporaryDirectory->path());
    environment.insert("LC_ALL", "C.UTF-8");
    process.setProcessEnvironment(environment);
    process.setStandardErrorFile(QProcess::nullDevice());
    process.setUnixProcessParameters(QProcess::UnixProcessFlag::CreateNewSession |
                                     QProcess::UnixProcessFlag::ResetSignalHandlers |
                                     QProcess::UnixProcessFlag::DisableCoreDumps);
    stopping = false;
    process.start(QCoreApplication::applicationFilePath(), {"--worker"});
}

void WorkerClient::request(const QJsonObject& request, int timeoutMilliseconds)
{
    if (hasPending)
        throw Failure("protocolFailed");
    pending = request;
    hasPending = true;
    if (timeoutMilliseconds > 0)
        timeout.start(timeoutMilliseconds);

    if (process.state() == QProcess::NotRunning)
        start();
    else
        process.write(QJsonDocument(pending).toJson(QJsonDocument::Compact) + '\n');
}

void WorkerClient::readResponses()
{
    responseBuffer += process.readAllStandardOutput();
    if (responseBuffer.size() > 64 * 1024 * 1024)
    {
        reportFailure("directoryLimit");
        return;
    }

    qsizetype end = -1;

    while ((end = responseBuffer.indexOf('\n')) >= 0)
    {
        const QByteArray line = responseBuffer.left(end);

        responseBuffer.remove(0, end + 1);
        QJsonParseError error;
        const QJsonObject response = QJsonDocument::fromJson(line, &error).object();

        if (error.error != QJsonParseError::NoError || response.isEmpty() || !hasPending)
        {
            reportFailure("protocolFailed");
            return;
        }
        if (response["event"] == "progress")
        {
            emit progressReceived(response["current"].toString().toULongLong(),
                                  response["total"].toString().toULongLong());
        }
        else
        {
            if (response["action"] != pending["action"])
            {
                reportFailure("protocolFailed");
                return;
            }
            timeout.stop();
            hasPending = false;
            emit responseReceived(response);
        }
    }
}

void WorkerClient::reportFailure(const QString& key)
{
    stop();
    emit failed(key);
}

void WorkerClient::stop()
{
    stopping = true;
    timeout.stop();
    const qint64 group = processGroup > 0 ? processGroup : process.processId();

    if (group > 0)
        kill(-group, SIGKILL);
    process.kill();
    process.waitForFinished(2000);
    processGroup = 0;
    hasPending = false;
    responseBuffer.clear();
    if (process.state() == QProcess::NotRunning)
        temporaryDirectory.reset();
}
