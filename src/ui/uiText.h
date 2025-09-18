#pragma once

#include <QHash>
#include <QObject>
#include <QString>
#include <QVariantList>

class UiText final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString filePath READ filePath NOTIFY filePathChanged)
    Q_PROPERTY(int revision READ revision NOTIFY revisionChanged)

public:
    static UiText& instance();

    [[nodiscard]] QString filePath() const;
    [[nodiscard]] int revision() const;

    Q_INVOKABLE QString text(const QString& key) const;
    Q_INVOKABLE QString format(const QString& key, const QVariantList& args) const;
    Q_INVOKABLE bool reload();

signals:
    void filePathChanged();
    void revisionChanged();

private:
    explicit UiText(QObject* parent = nullptr);

    [[nodiscard]] QString configuredFilePath() const;
    [[nodiscard]] bool loadValues(const QString& path);

    QString loadedFilePath;
    QHash<QString, QString> values;
    int revisionValue = 0;
};
