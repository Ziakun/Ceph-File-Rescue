#pragma once

#include <QJsonObject>
#include <QProcess>
#include <QTemporaryDir>
#include <QTimer>
#include <memory>

class WorkerClient final : public QObject
{
    Q_OBJECT

public:
    explicit WorkerClient(QObject* parent = nullptr);
    ~WorkerClient() override;
    void request(const QJsonObject& request, int timeoutMilliseconds);
    void stop();

signals:
    void responseReceived(const QJsonObject& response);
    void progressReceived(quint64 current, quint64 total);
    void failed(const QString& key);

private:
    void start();
    void readResponses();
    void reportFailure(const QString& key);

    QProcess process;
    QTimer timeout;
    std::unique_ptr<QTemporaryDir> temporaryDirectory;
    QByteArray responseBuffer;
    QJsonObject pending;
    bool hasPending = false;
    bool stopping = false;
    qint64 processGroup = 0;
};
