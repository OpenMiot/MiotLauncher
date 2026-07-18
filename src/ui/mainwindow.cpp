#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include <fstream>
#include <QIcon>
#include "version.h"
#include "dialogs/createinstancewindow.h"
#include <QDesktopServices>
#include <QUrl>
#include <QProcess>
#include <QOperatingSystemVersion>
#include "../utils/minecraftlauncher.h"
#include "visuals/fluent.h"

const QString defaultAccountsFile = "{\"selected\": -1, \"accounts\": []}\n";
const json accountsTypeMap = {
    {"microsoft", "MSA"},
    {"offline", "Офлайн"}
};

bool MainWindow::nativeEvent(const QByteArray &eventType, void *message, qintptr *result){
    bool proxyResult = nativeEventProxy(this, ui->windowTitle->height(), eventType, message, result);
    return proxyResult ? true : QMainWindow::nativeEvent(eventType, message, result);
}

void MainWindow::changeEvent(QEvent *event){
    if(event->type() == QEvent::WindowStateChange){
        if(this->isMaximized()){
            if (this->centralWidget()) {
                this->centralWidget()->setContentsMargins(8, 8, 8, 8);
            }
        }else{
            if (this->centralWidget()) {
                this->centralWidget()->setContentsMargins(0, 0, 0, 0);
            }
            if (this->centralWidget() && this->centralWidget()->layout()) {
                this->centralWidget()->layout()->activate();
            }
            this->updateGeometry();
            this->repaint();
        }
    }
    QMainWindow::changeEvent(event);
}


MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow){
    ui->setupUi(this);
    this->setWindowIcon(QIcon(":/icons/miot_launcher.png"));
    ui->instancesListWidget->setViewMode(QListView::IconMode);
    ui->instancesListWidget->setIconSize(QSize(64, 64));
    ui->instancesListWidget->setResizeMode(QListView::Adjust);
    ui->instancesListWidget->setGridSize(QSize(100, 100));
    ui->instancesListWidget->setMovement(QListView::Static);

    this->setWindowTitle(QString("Miot Launcher ") + PROJECT_VERSION_STR);
    trayIcon = new QSystemTrayIcon(this);
    trayIcon->setIcon(QIcon(":/icons/miot_launcher.png"));
    trayIcon->show();

    applyFluent(this, this->centralWidget(), QColor(20, 20, 20, 120), {
        {"minimize", ui->minimizeWindowButton},
        {"maximize", ui->maximizeWindowButton},
        {"close", ui->closeWindowButton}
    });

    connect(trayIcon, &QSystemTrayIcon::messageClicked, this, [this]() {
        if (this->isMinimized()) {
            this->showNormal();
        }
        this->show();
        this->activateWindow();
        this->raise();
    });

    connect(trayIcon, &QSystemTrayIcon::activated, this, [this]() {
        if (this->isMinimized()) {
            this->showNormal();
        }
        this->show();
        this->activateWindow();
        this->raise();
    });

    appdata = ".miotlauncher/";

    if(!fs::exists(appdata)){
        fs::create_directories(appdata);
    }

    fs::path accountsFilePath = appdata / "accounts.json";

    if(!fs::exists(accountsFilePath)){
        std::ofstream accountsFile(accountsFilePath);
        if (!accountsFile.is_open()) {
            qCritical() << "Error opening file!";
        }
        accountsFile.write(defaultAccountsFile.toUtf8().constData(), defaultAccountsFile.length());
        accountsFile.close();
    }

    accountsManager = AccountsManager();
    accountsManager.loadAccountsFromFile(accountsFilePath);
    accountSwitcher = new QMenu(ui->topPanel);
    int index = 0;
    for(const Account &account : accountsManager.getAccounts()){
        QIcon icon(":/icons/playerhead_placeholder.png");
        QAction *action = accountSwitcher->addAction(icon, account.getPlayerName() + " [" + QString::fromStdString(accountsTypeMap[account.getType().toStdString()].get<std::string>()) + "]");
        connect(action, &QAction::triggered, this, [this, account, icon, index]() {
            accountsManager.selectAccount(index);
            ui->accountSwitcherButton->setText(account.getPlayerName() + " [" + QString::fromStdString(accountsTypeMap[account.getType().toStdString()].get<std::string>()) + "]");
            ui->accountSwitcherButton->setIcon(icon);
        });
        index++;
    }
    accountSwitcher->addSeparator();
    QAction *manageAccountsAction = accountSwitcher->addAction("Управление аккаунтами...");
    ui->accountSwitcherButton->setMenu(accountSwitcher);
    Account* selectedAccount = accountsManager.getSelectedAccount();
    if(selectedAccount){
        ui->accountSwitcherButton->setText(selectedAccount->getPlayerName() + " [" + QString::fromStdString(accountsTypeMap[selectedAccount->getType().toStdString()].get<std::string>()) + "]");
    }
    ui->accountSwitcherButton->setIcon(QIcon(":/icons/playerhead_placeholder.png"));

    downloader = new Downloader(this);
    downloaderProgressDialog = new DownloaderProgressDialog(trayIcon, downloader, this);

    QMenu *foldersMenu = new QMenu(ui->topPanel);
    foldersMenu->addAction("Корневая папка лаунчера", [this](){
        QDesktopServices::openUrl(QUrl::fromLocalFile(QString::fromStdString(appdata.string())));
    });
    foldersMenu->addAction("Сборки", [this](){
        QDesktopServices::openUrl(QUrl::fromLocalFile(QString::fromStdString((appdata / "instances").string())));
    });
    ui->foldersButton->setMenu(foldersMenu);

    updateInstances();
}

void MainWindow::updateInstances(){
    ui->instancesListWidget->clear();
    if (fs::exists(appdata / "instances") && fs::is_directory(appdata / "instances")) {
        QIcon icon(":/icons/instance_icon_placeholder.png");
        for (const auto& entry : fs::directory_iterator(appdata / "instances")) {
            ui->instancesListWidget->addItem(new QListWidgetItem(icon, QString::fromStdString(entry.path().filename().string())));
        }
    }
    if(ui->instancesListWidget->count() > 0){
        ui->instancesListWidget->setCurrentItem(ui->instancesListWidget->item(0));
        ui->rightPane->setDisabled(false);
    }else{
        ui->rightPane->setDisabled(true);
    }
}


MainWindow::~MainWindow(){
    delete ui;
    delete accountSwitcher;
}


void MainWindow::on_createInstanceButton_clicked(){
    CreateInstanceWindow createInstanceWindow(appdata, downloaderProgressDialog, trayIcon, this);
    createInstanceWindow.exec();
}


void MainWindow::on_playInstanceButton_clicked(){
    QString instanceId = ui->instancesListWidget->selectedItems()[0]->text();
    fs::path instancePath = appdata / "instances" / instanceId.toStdString();

    MinecraftLauncher minecraftLauncher(instancePath);
    qDebug() << minecraftLauncher.jvmArguments();
    qDebug() << minecraftLauncher.gameArguments();
    minecraftLauncher.launchMinecraft();
}


void MainWindow::on_instancesListWidget_itemSelectionChanged(){
    ui->rightPane->setDisabled(ui->instancesListWidget->size().isEmpty() || ui->instancesListWidget->selectedItems().isEmpty());
}


void MainWindow::on_deleteInstanceButton_clicked(){
    QString instanceId = ui->instancesListWidget->selectedItems()[0]->text();
    fs::path instancePath = appdata / "instances" / instanceId.toStdString();
    fs::remove_all(instancePath);
    qDeleteAll(ui->instancesListWidget->selectedItems());
}

void MainWindow::closeEvent(QCloseEvent *event){
    if (trayIcon && trayIcon->isVisible()) {
        event->ignore();
        this->hide();
    } else {
        event->accept();
    }
}

void MainWindow::on_openMinecraftFolder_clicked(){
    QString instanceId = ui->instancesListWidget->selectedItems()[0]->text();
    fs::path instancePath = appdata / "instances" / instanceId.toStdString();
    fs::path minecraftPath = instancePath / ".minecraft";
    QDesktopServices::openUrl(QUrl::fromLocalFile(QString::fromStdString(minecraftPath.string())));
}


void MainWindow::on_closeWindowButton_clicked(){
    this->close();
}


void MainWindow::on_maximizeWindowButton_clicked(){
    if(!this->isMaximized()) this->setWindowState(Qt::WindowMaximized);
    else this->setWindowState(this->windowState() & ~Qt::WindowMaximized);
}


void MainWindow::on_minimizeWindowButton_clicked(){
    this->setWindowState(Qt::WindowMinimized);
}

