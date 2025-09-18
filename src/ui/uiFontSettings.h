#pragma once

#include <QObject>

class UiFontSettings final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int navigationFontDelta READ navigationFontDelta NOTIFY navigationFontDeltaChanged)
    Q_PROPERTY(int headerFontDelta READ headerFontDelta NOTIFY headerFontDeltaChanged)
    Q_PROPERTY(int contentFontDelta READ contentFontDelta NOTIFY contentFontDeltaChanged)
    Q_PROPERTY(int minimumFontDelta READ minimumFontDelta CONSTANT)
    Q_PROPERTY(int maximumFontDelta READ maximumFontDelta CONSTANT)

public:
    explicit UiFontSettings(QObject* parent = nullptr);

    [[nodiscard]] int navigationFontDelta() const;
    [[nodiscard]] int headerFontDelta() const;
    [[nodiscard]] int contentFontDelta() const;
    [[nodiscard]] int minimumFontDelta() const;
    [[nodiscard]] int maximumFontDelta() const;

    Q_INVOKABLE void decreaseNavigationFont();
    Q_INVOKABLE void increaseNavigationFont();
    Q_INVOKABLE void decreaseHeaderFont();
    Q_INVOKABLE void increaseHeaderFont();
    Q_INVOKABLE void decreaseContentFont();
    Q_INVOKABLE void increaseContentFont();

signals:
    void navigationFontDeltaChanged();
    void headerFontDeltaChanged();
    void contentFontDeltaChanged();

private:
    void setNavigationFontDelta(int value);
    void setHeaderFontDelta(int value);
    void setContentFontDelta(int value);

    int navigationFontDeltaValue = 0;
    int headerFontDeltaValue = 0;
    int contentFontDeltaValue = 0;
};
