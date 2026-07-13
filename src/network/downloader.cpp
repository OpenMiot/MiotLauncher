#include "downloader.h"

Downloader::Downloader(QObject *parent)
    : QObject(parent)
    , activeDownloads(0){
    manager = new QNetworkAccessManager(this);
}

void Downloader::startDownload(const QUrl &url, const QString &fileName){
    return startDownload(
        url,
        [fileName](const QByteArray& data){
            QFile file(fileName);
            if(!file.open(QIODevice::WriteOnly)) return;
            file.write(data);
            file.flush();
            file.close();
        },
        [](const QString errorString){

        }
    );
}

void Downloader::startDownload(const QUrl &url, std::function<void(const QByteArray&)> callback, std::function<void(QString)> errorCallback){
    if (activeDownloads < MAX_CONCURRENT) {
        doStartDownload(url, callback, errorCallback);
    } else {
        pendingQueue.append({url, callback, errorCallback});
    }
}

void Downloader::doStartDownload(const QUrl &url, std::function<void(const QByteArray&)> callback, std::function<void(QString)> errorCallback){
    activeDownloads++;

    QNetworkRequest request(url);
    QNetworkReply *reply = manager->get(request);

    emit downloadStarted(url, activeDownloads);

    connect(reply, &QNetworkReply::finished, this,
        [reply, callback, errorCallback, this](){
            if (reply->error() == QNetworkReply::NoError) {
                callback(reply->readAll());
            } else {
                errorCallback(reply->errorString());
            }
            onDownloadFinished();
            reply->deleteLater();
        }
    );
}

QNetworkAccessManager *Downloader::getManager(){
    return manager;
}

void Downloader::onDownloadFinished(){
    activeDownloads--;

    if(!pendingQueue.isEmpty() && activeDownloads < MAX_CONCURRENT){
        PendingRequest req = pendingQueue.takeFirst();
        doStartDownload(req.url, req.callback, req.errorCallback);
    }

    if(activeDownloads == 0){
        emit allDownloadsFinished();
    }
}
