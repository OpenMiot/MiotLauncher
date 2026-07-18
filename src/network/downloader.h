#ifndef DOWNLOADER_H
#define DOWNLOADER_H

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QFile>
#include <QUrl>
#include <QSystemTrayIcon>
#include <functional>

class Downloader : public QObject {
    Q_OBJECT
public:
    Downloader(QObject *parent = nullptr);
    void startDownload(const QUrl &url, const QString &fileName);
    void startDownload(const QUrl &url, std::function<void(const QByteArray&)> callback, std::function<void(QString)> error_callback);
    QNetworkAccessManager *getManager();

signals:
    void allDownloadsFinished();
    void downloadStarted(const QUrl &url, int activeDownloads);

protected:
    void doStartDownload(const QUrl &url, std::function<void(const QByteArray&)> callback, std::function<void(QString)> error_callback, int redirectCount = 0);

private slots:
    void onDownloadFinished();

private:
    struct PendingRequest {
        QUrl url;
        std::function<void(const QByteArray&)> callback;
        std::function<void(QString)> errorCallback;
    };
    QNetworkAccessManager *manager;
    int activeDownloads;
    QList<PendingRequest> pendingQueue;
    static constexpr int MAX_CONCURRENT = 15;
};

#endif // DOWNLOADER_H
