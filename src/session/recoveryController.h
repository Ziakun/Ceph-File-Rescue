#pragma once

#include "localOutput.h"
#include "workerClient.h"
#include "ui/fileModel.h"
#include <QJsonObject>
#include <QUrl>

class RecoveryController final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantMap state READ state NOTIFY stateChanged)
    Q_PROPERTY(QObject* files READ files CONSTANT)

public:
    explicit RecoveryController(QObject* parent = nullptr);
    ~RecoveryController() override;
    QVariantMap state() const;
    QObject* files();
    Q_INVOKABLE void connectProfile(const QString& name, const QString& configuration,
                                    const QString& identity);
    Q_INVOKABLE void loadProfile(int index);
    Q_INVOKABLE void selectPool(int index);
    Q_INVOKABLE void selectImage(int index);
    Q_INVOKABLE void selectSnapshot(int index);
    Q_INVOKABLE void openSnapshot();
    Q_INVOKABLE void mountFilesystem(int index);
    Q_INVOKABLE void navigate(const QString& path);
    Q_INVOKABLE void up();
    Q_INVOKABLE void back();
    Q_INVOKABLE void selectFile(int row);
    Q_INVOKABLE void activateFile(int row);
    Q_INVOKABLE void setFilter(const QString& text);
    Q_INVOKABLE void save(const QUrl& destination, bool replace = false);
    Q_INVOKABLE void cancel();
    Q_INVOKABLE void closeSession();
    Q_INVOKABLE void revealOutput();

signals:
    void stateChanged();
    void replacementRequested(const QUrl& destination);

private:
    void send(QJsonObject request, const QString& stage);
    void handleResponse(const QJsonObject& response);
    void navigateRaw(const QByteArray& path, bool fromHistory = false);
    void invalidate();
    void fail(const QString& key, int errorNumber = 0);
    void stopWorker();
    void clearFiles();
    void publish();

    QVariantMap values;
    FileModel fileModel;
    FileFilter fileFilter;
    WorkerClient worker;
    LocalOutput output;
    QJsonObject pending;
    QJsonObject source;
    QByteArray currentPath = "/";
    QByteArray requestedPath;
    QList<QByteArray> history;
    bool navigatingBack = false;
};
