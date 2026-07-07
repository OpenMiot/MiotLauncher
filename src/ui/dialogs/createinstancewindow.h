#ifndef CREATEINSTANCEWINDOW_H
#define CREATEINSTANCEWINDOW_H

#include <QDialog>
#include <nlohmann/json.hpp>
#include "../../network/downloader.h"
#include <filesystem>

using json = nlohmann::json;
namespace fs = std::filesystem;

namespace Ui {
class CreateInstanceWindow;
}

class CreateInstanceWindow : public QDialog
{
    Q_OBJECT

public:
    CreateInstanceWindow(const fs::path& appdata, Downloader* downloader, QWidget *parent = nullptr);
    ~CreateInstanceWindow();

private slots:
    void on_versionsTableWidget_itemSelectionChanged();

    void on_buttonBox_accepted();

private:
    Ui::CreateInstanceWindow *ui;
    const fs::path appdata;
    Downloader* downloader;
    json versionsManifest;
    json versions;
    json selectedVersion;
};

#endif // CREATEINSTANCEWINDOW_H
