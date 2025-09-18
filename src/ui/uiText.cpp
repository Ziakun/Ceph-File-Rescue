#include "uiText.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStringList>

#include <utility>

namespace
{
QString decodeTextValue(const QString& value)
{
    QString decoded;
    decoded.reserve(value.size());

    bool escaped = false;

    for (const QChar character : value)
    {
        if (!escaped && character == QLatin1Char('\\'))
        {
            escaped = true;
            continue;
        }

        if (escaped)
        {
            switch (character.toLatin1())
            {
            case 'n':
                decoded.append(QLatin1Char('\n'));
                break;
            case 'r':
                decoded.append(QLatin1Char('\r'));
                break;
            case 't':
                decoded.append(QLatin1Char('\t'));
                break;
            default:
                decoded.append(QLatin1Char('\\'));
                decoded.append(character);
                break;
            }

            escaped = false;
            continue;
        }

        decoded.append(character);
    }

    if (escaped)
        decoded.append(QLatin1Char('\\'));

    return decoded;
}

void parseIniContents(QString contents, QHash<QString, QString>* values)
{
    if (!values)
        return;

    if (contents.startsWith(QChar::ByteOrderMark))
        contents.remove(0, 1);

    const QStringList lines = contents.replace(QStringLiteral("\r\n"), QStringLiteral("\n"))
                                  .replace(QLatin1Char('\r'), QLatin1Char('\n'))
                                  .split(QLatin1Char('\n'));
    QString section;

    for (const QString& rawLine : lines)
    {
        const QString trimmed = rawLine.trimmed();

        if (trimmed.isEmpty() || trimmed.startsWith(QLatin1Char('#')) || trimmed.startsWith(QLatin1Char(';')))
        {
            continue;
        }

        if (trimmed.startsWith(QLatin1Char('[')) && trimmed.endsWith(QLatin1Char(']')))
        {
            section = trimmed.mid(1, trimmed.size() - 2).trimmed();
            continue;
        }

        const qsizetype separator = rawLine.indexOf(QLatin1Char('='));

        if (separator <= 0)
            continue;

        const QString key = rawLine.left(separator).trimmed();

        if (key.isEmpty())
            continue;

        const QString fullKey = section.isEmpty() ? key : section + QLatin1Char('/') + key;
        values->insert(fullKey, decodeTextValue(rawLine.mid(separator + 1).trimmed()));
    }
}

} // namespace

UiText::UiText(QObject* parent) : QObject(parent)
{
    reload();
}

UiText& UiText::instance()
{
    static UiText uiText;
    return uiText;
}

QString UiText::filePath() const
{
    return loadedFilePath;
}

int UiText::revision() const
{
    return revisionValue;
}

QString UiText::text(const QString& key) const
{
    return values.value(key.trimmed());
}

QString UiText::format(const QString& key, const QVariantList& args) const
{
    QString result = text(key);

    for (const QVariant& arg : args)
        result = result.arg(arg.toString());

    return result;
}

bool UiText::reload()
{
    const QString path = configuredFilePath();
    const bool pathChanged = loadedFilePath != path;

    loadedFilePath = path;

    if (pathChanged)
        emit filePathChanged();

    return loadValues(path);
}

QString UiText::configuredFilePath() const
{
    return QStringLiteral(":/lng/English.ini");
}

bool UiText::loadValues(const QString& path)
{
    QHash<QString, QString> loadedValues;
    QFile baseFile(path);

    if (!baseFile.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        values.clear();
        ++revisionValue;
        emit revisionChanged();
        return false;
    }

    parseIniContents(QString::fromUtf8(baseFile.readAll()), &loadedValues);

    values = std::move(loadedValues);
    ++revisionValue;
    emit revisionChanged();

    return true;
}
