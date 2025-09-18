#pragma once

#include <QAbstractListModel>
#include <QJsonArray>
#include <QJsonObject>
#include <QSortFilterProxyModel>

class FileModel final : public QAbstractListModel
{
    Q_OBJECT

public:
    explicit FileModel(QObject* parent = nullptr);
    int rowCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    void replace(const QJsonArray& entries);
    QJsonObject at(int row) const;

private:
    QJsonArray entries;
};

class FileFilter final : public QSortFilterProxyModel
{
    Q_OBJECT
    Q_PROPERTY(QString filter READ filter WRITE setFilter NOTIFY filterChanged)

public:
    explicit FileFilter(FileModel* source);
    QString filter() const;
    void setFilter(const QString& text);
    Q_INVOKABLE QVariantMap get(int row) const;

signals:
    void filterChanged();

protected:
    bool lessThan(const QModelIndex& left, const QModelIndex& right) const override;

private:
    FileModel* files;
    QString filterValue;
};
