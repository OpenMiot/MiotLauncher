#include "downloader.h"

Downloader::Downloader(QWidget *parent) : QObject(parent), activeDownloads(0){
    manager = new QNetworkAccessManager(this);
    downloaderProgressDialog = new DownloaderProgressDialog(parent);
}

void Downloader::startDownload(const QUrl &url, const QString &fileName){
    QNetworkRequest request(url);
    QNetworkReply *reply = manager->get(request);

    QFile *file = new QFile(fileName);
    file->open(QIODevice::WriteOnly);
    reply->setProperty("file", QVariant::fromValue(file));

    activeDownloads++;

    downloaderProgressDialog->open();

    connect(reply, &QNetworkReply::finished, this, &Downloader::onDownloadFinished);
}

QNetworkAccessManager *Downloader::getManager(){
    return manager;
}

void Downloader::onDownloadFinished(){
    QNetworkReply *reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply) return;

    QFile *file = qvariant_cast<QFile*>(reply->property("file"));
    if (reply->error() == QNetworkReply::NoError) {
        file->write(reply->readAll());
        file->flush();
    }

    file->close();
    delete file;
    reply->deleteLater();

    activeDownloads--;
    if (activeDownloads == 0) {
        downloaderProgressDialog->hide();
        emit allDownloadsFinished();
    }
}
