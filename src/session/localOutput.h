#pragma once

#include <QFileInfo>
#include <QTemporaryFile>
#include <memory>
#include <sys/stat.h>

class LocalOutput final
{
public:
    bool needsReplacement(const QString& path);
    void begin(const QString& path, bool replace);
    QString descriptorPath() const;
    QString finish(qint64 expectedSize, qint64 modified);
    void discard();

private:
    QString destination;
    QString confirmedPath;
    struct stat confirmedState{};
    bool hasConfirmedState = false;
    bool replacing = false;
    std::unique_ptr<QTemporaryFile> partial;
};
