#include "localOutput.h"
#include "failure.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <fcntl.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <linux/fs.h>

bool LocalOutput::needsReplacement(const QString& path)
{
    confirmedPath = QFileInfo(path).absoluteFilePath();
    const QByteArray nativePath = QFile::encodeName(confirmedPath);

    hasConfirmedState = lstat(nativePath.constData(), &confirmedState) == 0;
    if (!hasConfirmedState && errno != ENOENT)
        throw Failure("outputFailed", errno);
    if (hasConfirmedState && !S_ISREG(confirmedState.st_mode))
        throw Failure("outputNotRegular");

    return hasConfirmedState;
}

void LocalOutput::begin(const QString& path, bool replace)
{
    discard();
    destination = QFileInfo(path).absoluteFilePath();
    replacing = replace;

    if (replace && (!hasConfirmedState || destination != confirmedPath))
        throw Failure("outputChanged");
    const QString pattern =
        QFileInfo(destination).absolutePath() + QStringLiteral("/.cephFileRescue-XXXXXX.partial");

    partial = std::make_unique<QTemporaryFile>(pattern);
    if (!partial->open())
    {
        partial.reset();
        throw Failure("outputFailed");
    }
}

QString LocalOutput::descriptorPath() const
{
    return QStringLiteral("/proc/%1/fd/%2").arg(QCoreApplication::applicationPid()).arg(partial->handle());
}

QString LocalOutput::finish(qint64 expectedSize, qint64 modified)
{
    if (!partial || expectedSize < 0 || partial->size() != expectedSize)
        throw Failure("outputSize");
    if (fsync(partial->handle()) != 0)
        throw Failure("outputFailed", errno);

    timespec times[2]{{0, UTIME_OMIT}, {modified, 0}};

    futimens(partial->handle(), times);
    const QByteArray from = QFile::encodeName(partial->fileName());
    const QByteArray to = QFile::encodeName(destination);

    if (replacing)
    {
        struct stat current{};

        if (lstat(to.constData(), &current) != 0 || current.st_dev != confirmedState.st_dev ||
            current.st_ino != confirmedState.st_ino || current.st_size != confirmedState.st_size ||
            current.st_mtim.tv_sec != confirmedState.st_mtim.tv_sec ||
            current.st_mtim.tv_nsec != confirmedState.st_mtim.tv_nsec)
            throw Failure("outputChanged");
        if (::rename(from.constData(), to.constData()) != 0)
            throw Failure("outputFailed", errno);
    }
    else if (syscall(SYS_renameat2, AT_FDCWD, from.constData(), AT_FDCWD, to.constData(), RENAME_NOREPLACE) !=
             0)
        throw Failure(errno == EEXIST ? "outputChanged" : "outputFailed", errno);

    partial->setAutoRemove(false);
    partial.reset();

    return destination;
}

void LocalOutput::discard()
{
    partial.reset();
    destination.clear();
}
