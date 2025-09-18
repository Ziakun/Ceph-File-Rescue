#include "worker.h"
#include "ceph/cephClient.h"
#include "filesystem/snapshotFilesystem.h"
#include "failure.h"

#include <QJsonDocument>
#include <csignal>
#include <iostream>
#include <sys/prctl.h>
#include <unistd.h>

namespace
{
void send(const QJsonObject& response)
{
    const QByteArray bytes = QJsonDocument(response).toJson(QJsonDocument::Compact);

    std::cout.write(bytes.constData(), bytes.size());
    std::cout << '\n' << std::flush;
}

void stopOwnedSession(int)
{
    // The helper leads a private process group, including its appliance children.
    kill(0, SIGKILL);
}

QByteArray pathArgument(const QJsonObject& request)
{
    const QByteArray path = rawName(request, "path");

    if (!path.startsWith('/') || path.contains('\0'))
        throw Failure("pathInvalid");

    return path;
}
} // namespace

int runWorker()
{
    signal(SIGTERM, stopOwnedSession);
    prctl(PR_SET_PDEATHSIG, SIGTERM);
    if (getppid() == 1)
        return 1;

    CephClient ceph;
    SnapshotFilesystem filesystem(
        [](uint64_t current, uint64_t total)
        {
            send({{"event", "progress"},
                  {"current", QString::number(current)},
                  {"total", QString::number(total)}});
        });
    QJsonObject openedSource;
    std::string line;

    while (std::getline(std::cin, line))
    {
        const QJsonObject request = QJsonDocument::fromJson(QByteArray::fromStdString(line)).object();
        const QString action = request["action"].toString();
        QJsonObject response{{"action", action}};
        const auto verifySource = [&]
        {
            try
            {
                ceph.verify(openedSource);
            }
            catch (const Failure& error)
            {
                filesystem.close();
                openedSource = {};
                response["invalidated"] = true;
                throw Failure("sourceUnavailable", error.code);
            }
        };

        try
        {
            if (action == "connect")
            {
                filesystem.close();
                openedSource = {};
                response["items"] = ceph.connectCluster(request["profile"].toObject());
            }
            else if (action == "images")
                response["items"] = ceph.images(rawName(request, "pool"));
            else if (action == "snapshots")
                response["items"] = ceph.snapshots(rawName(request, "image"));
            else if (action == "open")
            {
                filesystem.close();
                openedSource = request["source"].toObject();
                verifySource();
                ceph.validateDiskContents(openedSource);
                response["items"] = filesystem.open(ceph.transport(openedSource), ceph.userId());
                verifySource();
                response["source"] = openedSource;
            }
            else
            {
                if (openedSource.isEmpty())
                    throw Failure("notMounted");
                verifySource();

                if (action == "mount")
                {
                    filesystem.mount(rawName(request, "device"));
                    response["items"] = filesystem.list("/");
                }
                else if (action == "list")
                    response["items"] = filesystem.list(pathArgument(request));
                else if (action == "preview")
                    response["preview"] = filesystem.preview(pathArgument(request));
                else if (action == "download")
                    response["file"] =
                        filesystem.download(pathArgument(request), request["output"].toString().toLatin1());
                else if (action == "close")
                {
                    filesystem.close();
                    openedSource = {};
                }
                else
                    throw Failure("protocolFailed");

                if (!openedSource.isEmpty())
                    verifySource();
            }
            response["ok"] = true;
        }
        catch (const Failure& failure)
        {
            response["ok"] = false;
            response["error"] = QString::fromLatin1(failure.what());
            response["errno"] = failure.code;
            // A failed native identity check invalidates all appliance results.
            if (action == "open" || QString::fromLatin1(failure.what()) == "selectionChanged" ||
                QString::fromLatin1(failure.what()) == "snapshotMissing")
            {
                filesystem.close();
                openedSource = {};
                response["invalidated"] = true;
            }
        }
        catch (const std::exception&)
        {
            response["ok"] = false;
            response["error"] = "operationFailed";
        }
        send(response);
    }

    return 0;
}
