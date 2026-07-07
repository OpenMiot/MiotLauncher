#ifndef DOWNLOADER_H
#define DOWNLOADER_H

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QFile>
#include <QUrl>
#include "../ui/dialogs/downloaderprogressdialog.h"

class Downloader : public QObject {
    Q_OBJECT
public:
    Downloader(QWidget *parent = nullptr);
    void startDownload(const QUrl &url, const QString &fileName);
    QNetworkAccessManager *getManager();

signals:
    void allDownloadsFinished();

private slots:
    void onDownloadFinished();

private:
    QNetworkAccessManager *manager;
    int activeDownloads;
    DownloaderProgressDialog *downloaderProgressDialog;
};

#endif // DOWNLOADER_H
