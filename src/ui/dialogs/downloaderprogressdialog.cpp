#include "downloaderprogressdialog.h"
#include "ui_downloaderprogressdialog.h"

DownloaderProgressDialog::DownloaderProgressDialog(QSystemTrayIcon *trayIcon, Downloader *downloader, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::DownloaderProgressDialog)
    , trayIcon(trayIcon)
    , downloader(downloader){
    ui->setupUi(this);
    setWindowFlags(this->windowFlags() & ~Qt::WindowCloseButtonHint);

    connect(downloader, &Downloader::downloadStarted, this, [this](const QUrl &url, int activeDownloads){
        this->show();
    });
    connect(downloader, &Downloader::allDownloadsFinished, this, [this](){
        this->hide();
    });
}

DownloaderProgressDialog::~DownloaderProgressDialog(){
    delete ui;
}

Downloader *DownloaderProgressDialog::getDownloader(){
    return downloader;
}