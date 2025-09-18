#include "recoveryController.h"
#include "failure.h"
#include "ui/uiText.h"

#include <QJsonArray>

void RecoveryController::handleResponse(const QJsonObject& response)
{
    if (!values["busy"].toBool())
        return;
    values["busy"] = false;
    values["progress"] = -1.0;

    if (response["action"] != pending["action"])
    {
        stopWorker();
        invalidate();
        fail("protocolFailed");
        return;
    }
    if (!response["ok"].toBool())
    {
        if (response["invalidated"].toBool())
        {
            stopWorker();
            invalidate();
        }
        fail(response["error"].toString(), response["errno"].toInt());
        return;
    }

    const QString action = response["action"].toString();
    const QVariantList items = response["items"].toArray().toVariantList();

    if (action == "connect")
    {
        values["connected"] = true;
        values["pools"] = items;
        values["stage"] = items.isEmpty() ? "status/noPools" : "status/connected";
    }
    else if (action == "images")
    {
        values["images"] = items;
        values["stage"] = items.isEmpty() ? "status/noImages" : "status/chooseImage";
    }
    else if (action == "snapshots")
    {
        values["snapshots"] = items;
        values["stage"] = items.isEmpty() ? "status/noSnapshots" : "status/chooseSnapshot";
    }
    else if (action == "open")
    {
        source = response["source"].toObject();
        values["source"] = source.toVariantMap();
        values["opened"] = true;
        values["filesystems"] = items;
        values["filesystemIndex"] = -1;
        values["stage"] = items.isEmpty() ? "status/noFilesystems" : "status/chooseFilesystem";
    }
    else if (action == "mount" || action == "list")
    {
        if (action == "list" && requestedPath != currentPath)
        {
            if (navigatingBack && !history.isEmpty())
                history.removeLast();
            else
                history.append(currentPath);
        }
        currentPath = requestedPath;
        values["path"] = QString::fromUtf8(currentPath);
        values["canBack"] = !history.isEmpty();
        values["mounted"] = true;
        values["selected"] = QVariantMap{};
        values["preview"] = "";
        values["previewNote"] = "";
        fileModel.replace(response["items"].toArray());
        values["stage"] = items.isEmpty() ? "status/emptyDirectory" : "status/browsing";
    }
    else if (action == "preview")
    {
        const QJsonObject preview = response["preview"].toObject();

        values["preview"] = preview["text"].toString();
        values["previewNote"] = preview["binary"].toBool() ? UiText::instance().text("workspace/binary")
                                : preview["truncated"].toBool()
                                    ? UiText::instance().text("workspace/truncated")
                                    : QString{};
        values["stage"] = "status/browsing";
    }
    else if (action == "download")
    {
        const QJsonObject file = response["file"].toObject();

        try
        {
            values["output"] =
                output.finish(file["size"].toString().toLongLong(), file["modified"].toString().toLongLong());
            values["stage"] = "status/saved";
        }
        catch (const Failure& error)
        {
            fail(QString::fromLatin1(error.what()), error.code);
            return;
        }
    }
    publish();
}
