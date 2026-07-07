#include "downloaderprogressdialog.h"
#include "ui_downloaderprogressdialog.h"

DownloaderProgressDialog::DownloaderProgressDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::DownloaderProgressDialog){
    ui->setupUi(this);
    setWindowFlags(this->windowFlags() & ~Qt::WindowCloseButtonHint);
}

DownloaderProgressDialog::~DownloaderProgressDialog(){
    delete ui;
}
