#ifndef DOWNLOADERPROGRESSDIALOG_H
#define DOWNLOADERPROGRESSDIALOG_H

#include <QDialog>

namespace Ui {
class DownloaderProgressDialog;
}

class DownloaderProgressDialog : public QDialog
{
    Q_OBJECT

public:
    explicit DownloaderProgressDialog(QWidget *parent = nullptr);
    ~DownloaderProgressDialog();

private:
    Ui::DownloaderProgressDialog *ui;
};

#endif // DOWNLOADERPROGRESSDIALOG_H
