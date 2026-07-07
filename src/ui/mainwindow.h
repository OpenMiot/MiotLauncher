#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QMenu>
#include <filesystem>
#include "../network/downloader.h"
#include "../utils/accountsmanager.h"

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

private slots:
    void on_createInstanceButton_clicked();

private:
    Ui::MainWindow *ui;
    QMenu *accountSwitcher;
    fs::path appdata;
    AccountsManager accountsManager;
    Downloader* downloader;
};
#endif // MAINWINDOW_H
