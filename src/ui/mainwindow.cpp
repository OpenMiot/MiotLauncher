#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include <fstream>
#include <QIcon>
#include "version.h"
#include "dialogs/createinstancewindow.h"
#include <QDesktopServices>
#include <QUrl>

const QString defaultAccountsFile = "{\"selected\": -1, \"accounts\": []}\n";
const json accountsTypeMap = {
    {"microsoft", "MSA"},
    {"offline", "Офлайн"}
};


MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow){
    ui->setupUi(this);
    this->setWindowIcon(QIcon(":/icons/miot_launcher.png"));
    ui->instancesListWidget->setViewMode(QListView::IconMode);
    ui->instancesListWidget->setIconSize(QSize(64, 64));
    ui->instancesListWidget->setResizeMode(QListView::Adjust); // Перестраивать сетку при изменении окна
    ui->instancesListWidget->setGridSize(QSize(100, 100));     // Размер ячейки под один элемент (иконка + текст)
    ui->instancesListWidget->setMovement(QListView::Static);

    this->setWindowTitle(QString("Miot Launcher ") + PROJECT_VERSION_STR);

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
    for(Account account : accountsManager.getAccounts()){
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

    if (fs::exists(appdata / "instances") && fs::is_directory(appdata / "instances")) {
        QIcon icon(":/icons/instance_icon_placeholder.png");
        for (const auto& entry : fs::directory_iterator(appdata / "instances")) {
            ui->instancesListWidget->addItem(new QListWidgetItem(icon, QString::fromStdString(entry.path().filename().string())));
        }
    }

    downloader = new Downloader(this);

    QMenu *foldersMenu = new QMenu(ui->topPanel);
    foldersMenu->addAction("Корневая папка лаунчера", [this](){
        QDesktopServices::openUrl(QUrl::fromLocalFile(QString::fromStdString(appdata.string())));
    });
    foldersMenu->addAction("Сборки", [this](){
        QDesktopServices::openUrl(QUrl::fromLocalFile(QString::fromStdString((appdata / "instances").string())));
    });
    ui->foldersButton->setMenu(foldersMenu);
}

MainWindow::~MainWindow(){
    delete ui;
    delete accountSwitcher;
}


void MainWindow::on_createInstanceButton_clicked(){
    CreateInstanceWindow createInstanceWindow(appdata, downloader, this);
    createInstanceWindow.exec();
}

