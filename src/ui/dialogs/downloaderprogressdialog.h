#ifndef DOWNLOADERPROGRESSDIALOG_H
#define DOWNLOADERPROGRESSDIALOG_H

#include <QDialog>
#include <QSystemTrayIcon>
#include "../../network/downloader.h"

namespace Ui {
class DownloaderProgressDialog;
}

class DownloaderProgressDialog : public QDialog
{
    Q_OBJECT

public:
    explicit DownloaderProgressDialog(QSystemTrayIcon *trayIcon, Downloader *downloader, QWidget *parent = nullptr);
    ~DownloaderProgressDialog();
    Downloader *getDownloader();

private:
    Ui::DownloaderProgressDialog *ui;
    QSystemTrayIcon *trayIcon;
    Downloader *downloader;
};

#endif // DOWNLOADERPROGRESSDIALOG_H
