#include "session/failure.h"
#include "session/localOutput.h"
#include "session/recoveryController.h"
#include "session/worker.h"
#include "ui/fileModel.h"
#include "ui/uiFontSettings.h"

#include <QCoreApplication>
#include <QFile>
#include <QJsonArray>
#include <QProcess>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

namespace
{
QByteArray readFile(const QString& path)
{
    QFile file(path);

    if (!file.open(QIODevice::ReadOnly))
        return {};

    return file.readAll();
}

bool writeFile(const QString& path, const QByteArray& bytes)
{
    QFile file(path);

    return file.open(QIODevice::WriteOnly | QIODevice::Truncate) && file.write(bytes) == bytes.size();
}

bool writeFromChild(const QString& path, const QByteArray& bytes)
{
    QProcess writer;

    writer.start(QCoreApplication::applicationFilePath(),
                 {"--write", path, QString::fromLatin1(bytes.toBase64())});

    return writer.waitForFinished(3000) && writer.exitCode() == 0;
}
} // namespace

class RecoveryChecks final : public QObject
{
    Q_OBJECT

private slots:
    void publishOnlyCompleteOutput()
    {
        QTemporaryDir directory;
        LocalOutput output;
        const QString destination = directory.filePath("recovered.conf");
        const QByteArray original("host=localhost\nport=443\n\0tail", 28);

        QVERIFY(!output.needsReplacement(destination));
        output.begin(destination, false);
        QVERIFY(writeFromChild(output.descriptorPath(), original));
        QVERIFY(!QFileInfo::exists(destination));
        QCOMPARE(output.finish(original.size(), 1700000000), destination);
        QCOMPARE(readFile(destination), original);
        QCOMPARE(QFileInfo(destination).lastModified().toSecsSinceEpoch(), 1700000000);
    }

    void protectExistingAndChangedDestinations()
    {
        QTemporaryDir directory;
        LocalOutput output;
        const QString destination = directory.filePath("existing.conf");

        QVERIFY(writeFile(destination, "keep this"));
        QVERIFY(output.needsReplacement(destination));
        output.begin(destination, true);
        QVERIFY(writeFromChild(output.descriptorPath(), "snapshot"));
        QVERIFY(writeFile(destination, "a newer local edit"));
        QVERIFY_EXCEPTION_THROWN(output.finish(8, 1700000000), Failure);
        output.discard();
        QCOMPARE(readFile(destination), QByteArray("a newer local edit"));
        QCOMPARE(QDir(directory.path()).entryList(QDir::Files | QDir::Hidden).size(), 1);

        QVERIFY(output.needsReplacement(destination));
        output.begin(destination, true);
        QVERIFY(writeFromChild(output.descriptorPath(), "snapshot"));
        output.finish(8, 1700000000);
        QCOMPARE(readFile(destination), QByteArray("snapshot"));
    }

    void cancelAndSizeMismatchLeaveNoOutput()
    {
        QTemporaryDir directory;
        LocalOutput output;
        const QString destination = directory.filePath("result");

        QVERIFY(!output.needsReplacement(destination));
        output.begin(destination, false);
        QVERIFY(writeFromChild(output.descriptorPath(), "partial"));
        QVERIFY_EXCEPTION_THROWN(output.finish(1000, 1700000000), Failure);
        output.discard();
        QVERIFY(!QFileInfo::exists(destination));
        QVERIFY(QDir(directory.path()).entryList(QDir::Files | QDir::Hidden).isEmpty());

        output.begin(destination, false);
        QVERIFY(writeFromChild(output.descriptorPath(), "partial"));
        output.discard();
        QVERIFY(QDir(directory.path()).entryList(QDir::Files | QDir::Hidden).isEmpty());
    }

    void doNotClobberAnUnconfirmedFile()
    {
        QTemporaryDir directory;
        LocalOutput output;
        const QString destination = directory.filePath("result");

        QVERIFY(!output.needsReplacement(destination));
        output.begin(destination, false);
        QVERIFY(writeFromChild(output.descriptorPath(), "snapshot"));
        QVERIFY(writeFile(destination, "new local file"));
        QVERIFY_EXCEPTION_THROWN(output.finish(8, 1700000000), Failure);
        output.discard();
        QCOMPARE(readFile(destination), QByteArray("new local file"));
    }

    void preserveExactFilenameIdentity()
    {
        FileModel model;
        FileFilter filter(&model);
        const QByteArray first("/\xff.conf", 7);
        const QByteArray second("/\xfe.conf", 7);

        model.replace(QJsonArray{QJsonObject{{"name", QString::fromUtf8(first.mid(1))},
                                             {"type", "file"},
                                             {"path", QString::fromLatin1(first.toBase64())}},
                                 QJsonObject{{"name", QString::fromUtf8(second.mid(1))},
                                             {"type", "file"},
                                             {"path", QString::fromLatin1(second.toBase64())}}});
        QCOMPARE(filter.rowCount(), 2);
        QVERIFY(filter.get(0)["path"] != filter.get(1)["path"]);
        filter.setFilter("conf");
        QCOMPARE(filter.rowCount(), 2);
        QVERIFY(filter.get(0)["path"] != filter.get(1)["path"]);
    }

    void actualWorkerReportsMissingConfigurationAndCancels()
    {
        QTemporaryDir directory;
        RecoveryController controller;

        controller.connectProfile("Disposable", directory.filePath("missing.conf"), "client.rescue");
        QTRY_VERIFY_WITH_TIMEOUT(!controller.state()["busy"].toBool(), 5000);
        QVERIFY(!controller.state()["connected"].toBool());
        QVERIFY(controller.state()["error"].toString().contains("Configuration file not found"));
        controller.connectProfile("Disposable", directory.filePath("missing.conf"), "client.rescue");
        controller.cancel();
        QVERIFY(!controller.state()["busy"].toBool());
        QCOMPARE(controller.state()["stage"].toString(), QString("status/cancelled"));
        controller.connectProfile("Disposable", directory.filePath("missing.conf"), "client.rescue");
        QTRY_VERIFY_WITH_TIMEOUT(!controller.state()["busy"].toBool(), 5000);
        QVERIFY(controller.state()["error"].toString().contains("Configuration file not found"));
    }

    void fontSettingsPersistWithinBounds()
    {
        UiFontSettings settings;

        for (int step = 0; step < 10; ++step)
        {
            settings.increaseNavigationFont();
            settings.decreaseHeaderFont();
            settings.increaseContentFont();
        }
        UiFontSettings reloaded;

        QCOMPARE(reloaded.navigationFontDelta(), 4);
        QCOMPARE(reloaded.headerFontDelta(), -2);
        QCOMPARE(reloaded.contentFontDelta(), 4);
    }
};

int main(int argc, char* argv[])
{
    QCoreApplication application(argc, argv);

    if (argc == 2 && QByteArray(argv[1]) == "--worker")
        return runWorker();
    if (argc == 4 && QByteArray(argv[1]) == "--write")
        return writeFile(QString::fromLocal8Bit(argv[2]), QByteArray::fromBase64(argv[3])) ? 0 : 1;

    QTemporaryDir settingsDirectory;

    QCoreApplication::setOrganizationName("CephFileRescueChecks");
    QCoreApplication::setApplicationName("RecoveryChecks");
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDirectory.path());

    RecoveryChecks checks;

    return QTest::qExec(&checks, argc, argv);
}

#include "recoveryChecks.moc"
