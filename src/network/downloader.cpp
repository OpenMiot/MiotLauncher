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

void Downloader::doStartDownload(const QUrl &url, std::function<void(const QByteArray&)> callback, std::function<void(QString)> errorCallback, int redirectCount){
    qDebug() << "downloading " << url;

    if(!redirectCount) activeDownloads++;

    if (redirectCount > 10) {
        errorCallback("Too many redirects");
        return;
    }

    QNetworkRequest request(url);
    QNetworkReply *reply = manager->get(request);

    emit downloadStarted(url, activeDownloads);

    connect(reply, &QNetworkReply::finished, this,
        [reply, callback, errorCallback, this, redirectCount, url](){
            QVariant status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute);
            int statusCode = status.toInt();

            qDebug() << statusCode << " " << url << (300 <= statusCode && statusCode < 400);

            if (300 <= statusCode && statusCode < 400) {
                QUrl newUrl = reply->attribute(QNetworkRequest::RedirectionTargetAttribute).toUrl();
                if (!newUrl.isValid()) {
                    errorCallback("Invalid redirect");
                    reply->deleteLater();
                    onDownloadFinished();
                    return;
                }
                if (newUrl.isRelative()) {
                    newUrl = url.resolved(newUrl);
                }
                reply->deleteLater();
                qDebug() << "redirect " << newUrl;
                return doStartDownload(newUrl, callback, errorCallback, redirectCount + 1);;
            }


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
