#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QMenu>
#include <filesystem>
#include <QListWidgetItem>
#include <QSystemTrayIcon>
#include <QCloseEvent>
#include "../network/downloader.h"
#include "../utils/accountsmanager.h"
#include "dialogs/downloaderprogressdialog.h"

namespace fs = std::filesystem;
QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void closeEvent(QCloseEvent *event) override;
    bool nativeEvent(const QByteArray &eventType, void *message, qintptr *result) override;
    void changeEvent(QEvent *event) override;


private slots:
    void on_createInstanceButton_clicked();
    void on_playInstanceButton_clicked();
    void on_instancesListWidget_itemSelectionChanged();
    void on_deleteInstanceButton_clicked();
    void on_openMinecraftFolder_clicked();

    void on_closeWindowButton_clicked();

    void on_maximizeWindowButton_clicked();

    void on_minimizeWindowButton_clicked();

public slots:
    void updateInstances();

private:
    Ui::MainWindow *ui;
    QMenu *accountSwitcher;
    fs::path appdata;
    AccountsManager accountsManager;
    Downloader *downloader;
    DownloaderProgressDialog *downloaderProgressDialog;
    QSystemTrayIcon *trayIcon;
};
#endif // MAINWINDOW_H
