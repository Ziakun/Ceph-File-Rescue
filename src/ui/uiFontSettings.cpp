#include "uiFontSettings.h"

#include <QSettings>
#include <QString>
#include <QtGlobal>

namespace
{
constexpr int minimumAllowedFontDelta = -2;
constexpr int maximumAllowedFontDelta = 4;

QString settingsGroup()
{
    return QStringLiteral("appearance");
}

int boundedFontDelta(int value)
{
    return qBound(minimumAllowedFontDelta, value, maximumAllowedFontDelta);
}

int readFontDelta(QSettings* settings, const QString& key)
{
    bool isInteger = false;
    const int value = settings->value(key, 0).toInt(&isInteger);

    return isInteger ? boundedFontDelta(value) : 0;
}

void writeFontDelta(const QString& key, int value)
{
    QSettings settings;

    settings.beginGroup(settingsGroup());
    settings.setValue(key, value);
    settings.endGroup();
    settings.sync();
}
} // namespace

UiFontSettings::UiFontSettings(QObject* parent) : QObject(parent)
{
    QSettings settings;

    settings.beginGroup(settingsGroup());
    navigationFontDeltaValue = readFontDelta(&settings, QStringLiteral("navigationFontDelta"));
    headerFontDeltaValue = readFontDelta(&settings, QStringLiteral("headerFontDelta"));
    contentFontDeltaValue = readFontDelta(&settings, QStringLiteral("contentFontDelta"));
    settings.endGroup();
}

int UiFontSettings::navigationFontDelta() const
{
    return navigationFontDeltaValue;
}

int UiFontSettings::headerFontDelta() const
{
    return headerFontDeltaValue;
}

int UiFontSettings::contentFontDelta() const
{
    return contentFontDeltaValue;
}

int UiFontSettings::minimumFontDelta() const
{
    return minimumAllowedFontDelta;
}

int UiFontSettings::maximumFontDelta() const
{
    return maximumAllowedFontDelta;
}

void UiFontSettings::decreaseNavigationFont()
{
    setNavigationFontDelta(navigationFontDeltaValue - 1);
}

void UiFontSettings::increaseNavigationFont()
{
    setNavigationFontDelta(navigationFontDeltaValue + 1);
}

void UiFontSettings::decreaseHeaderFont()
{
    setHeaderFontDelta(headerFontDeltaValue - 1);
}

void UiFontSettings::increaseHeaderFont()
{
    setHeaderFontDelta(headerFontDeltaValue + 1);
}

void UiFontSettings::decreaseContentFont()
{
    setContentFontDelta(contentFontDeltaValue - 1);
}

void UiFontSettings::increaseContentFont()
{
    setContentFontDelta(contentFontDeltaValue + 1);
}

void UiFontSettings::setNavigationFontDelta(int value)
{
    const int boundedValue = boundedFontDelta(value);

    if (navigationFontDeltaValue == boundedValue)
        return;

    navigationFontDeltaValue = boundedValue;
    writeFontDelta(QStringLiteral("navigationFontDelta"), boundedValue);
    emit navigationFontDeltaChanged();
}

void UiFontSettings::setHeaderFontDelta(int value)
{
    const int boundedValue = boundedFontDelta(value);

    if (headerFontDeltaValue == boundedValue)
        return;

    headerFontDeltaValue = boundedValue;
    writeFontDelta(QStringLiteral("headerFontDelta"), boundedValue);
    emit headerFontDeltaChanged();
}

void UiFontSettings::setContentFontDelta(int value)
{
    const int boundedValue = boundedFontDelta(value);

    if (contentFontDeltaValue == boundedValue)
        return;

    contentFontDeltaValue = boundedValue;
    writeFontDelta(QStringLiteral("contentFontDelta"), boundedValue);
    emit contentFontDeltaChanged();
}
