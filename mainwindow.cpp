#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include <fstream>
#include <QIcon>
#include <QObject>


MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow){
    ui->setupUi(this);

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
        QString defaultAccountsFile = "[]\n";
        accountsFile.write(defaultAccountsFile.toUtf8().constData(), defaultAccountsFile.length());
        accountsFile.close();
    }

    json accountsTypeMap = {
        {"microsoft", "MSA"},
        {"offline", "Офлайн"}
    };

    accountsManager = AccountsManager();
    accountsManager.loadAccountsFromFile(accountsFilePath);
    accountSwitcher = new QMenu(ui->topPanel);
    QIcon icon(":/assets/playerhead_placeholder.png");
    int index = 0;
    for(Account account : accountsManager.getAccounts()){
        QAction *action = accountSwitcher->addAction(icon, account.getUsername() + " [" + QString::fromStdString(accountsTypeMap[account.getType().toStdString()].get<std::string>()) + "]");
        connect(action, &QAction::triggered, this, [this, account, accountsTypeMap, icon, index]() {
            accountsManager.selectAccount(index);
            ui->accountSwitcherButton->setText(account.getUsername() + " [" + QString::fromStdString(accountsTypeMap[account.getType().toStdString()].get<std::string>()) + "]");
            ui->accountSwitcherButton->setIcon(icon);
        });
        index++;
    }
    accountSwitcher->addSeparator();
    QAction *manageAccountsAction = accountSwitcher->addAction("Управление аккаунтами...");
    ui->accountSwitcherButton->setMenu(accountSwitcher);
    Account* selectedAccount = accountsManager.getSelectedAccount();
    if(selectedAccount){
        ui->accountSwitcherButton->setText(selectedAccount->getUsername() + " [" + QString::fromStdString(accountsTypeMap[selectedAccount->getType().toStdString()].get<std::string>()) + "]");
    }
    ui->accountSwitcherButton->setIcon(icon);
}

MainWindow::~MainWindow(){
    delete ui;
    delete accountSwitcher;
}

