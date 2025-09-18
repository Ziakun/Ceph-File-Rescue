#include "fileModel.h"

FileModel::FileModel(QObject* parent) : QAbstractListModel(parent)
{
}

int FileModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : entries.size();
}

QVariant FileModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= entries.size())
        return {};

    const QJsonObject entry = entries[index.row()].toObject();

    switch (role)
    {
    case Qt::UserRole + 1:
        return entry.value(QLatin1StringView("name")).toVariant();
    case Qt::UserRole + 2:
        return entry.value(QLatin1StringView("size")).toVariant();
    case Qt::UserRole + 3:
        return entry.value(QLatin1StringView("modified")).toVariant();
    case Qt::UserRole + 4:
        return entry.value(QLatin1StringView("type")).toVariant();
    case Qt::UserRole + 5:
        return entry.value(QLatin1StringView("path")).toVariant();
    default:
        return {};
    }
}

QHash<int, QByteArray> FileModel::roleNames() const
{
    static const QHash<int, QByteArray> roles{{Qt::UserRole + 1, "name"},
                                              {Qt::UserRole + 2, "size"},
                                              {Qt::UserRole + 3, "modified"},
                                              {Qt::UserRole + 4, "type"},
                                              {Qt::UserRole + 5, "path"}};

    return roles;
}

void FileModel::replace(const QJsonArray& value)
{
    beginResetModel();
    entries = value;
    endResetModel();
}

QJsonObject FileModel::at(int row) const
{
    return row >= 0 && row < entries.size() ? entries[row].toObject() : QJsonObject{};
}

FileFilter::FileFilter(FileModel* source) : QSortFilterProxyModel(source), files(source)
{
    setSourceModel(source);
    setFilterRole(Qt::UserRole + 1);
    setSortRole(Qt::UserRole + 1);
    setFilterCaseSensitivity(Qt::CaseInsensitive);
    sort(0);
}

QString FileFilter::filter() const
{
    return filterValue;
}

void FileFilter::setFilter(const QString& text)
{
    filterValue = text;
    setFilterFixedString(text);
    emit filterChanged();
}

QVariantMap FileFilter::get(int row) const
{
    return files->at(mapToSource(index(row, 0)).row()).toVariantMap();
}

bool FileFilter::lessThan(const QModelIndex& left, const QModelIndex& right) const
{
    const bool leftDirectory = files->data(left, Qt::UserRole + 4) == "directory";
    const bool rightDirectory = files->data(right, Qt::UserRole + 4) == "directory";

    if (leftDirectory != rightDirectory)
        return leftDirectory;

    return QString::localeAwareCompare(files->data(left, Qt::UserRole + 1).toString(),
                                       files->data(right, Qt::UserRole + 1).toString()) < 0;
}
