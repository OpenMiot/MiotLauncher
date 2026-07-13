#ifndef CREATEINSTANCEWINDOW_H
#define CREATEINSTANCEWINDOW_H

#include <QDialog>
#include <QSystemTrayIcon>
#include <nlohmann/json.hpp>
#include "downloaderprogressdialog.h"
#include "../mainwindow.h"
#include <filesystem>
#include <QPointer>

using json = nlohmann::json;
namespace fs = std::filesystem;

namespace Ui {
class CreateInstanceWindow;
}

class CreateInstanceWindow : public QDialog
{
    Q_OBJECT

public:
    CreateInstanceWindow(const fs::path& appdata, DownloaderProgressDialog* downloaderProgressDialog, QSystemTrayIcon *trayIcon, QPointer<MainWindow> parent);
    ~CreateInstanceWindow();

private slots:
    void on_versionsTableWidget_itemSelectionChanged();

    void on_buttonBox_accepted();

private:
    Ui::CreateInstanceWindow *ui;
    const fs::path appdata;
    DownloaderProgressDialog *downloaderProgressDialog;
    QSystemTrayIcon *trayIcon;
    json versionsManifest;
    json versions;
    json selectedVersion;
    QPointer<MainWindow> mainWindow;
};

#endif // CREATEINSTANCEWINDOW_H
