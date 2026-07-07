#include "accountsmanager.h"
#include <fstream>
#include <QDebug>

AccountsManager::AccountsManager() {}

json AccountsManager::readAccountsFromFile(const fs::path& filepath) {
    this->filepath = filepath;

    std::ifstream file(filepath);
    if(!file.is_open()){
        qCritical() << "Cannot load accounts from file " + filepath.string();
        return {};
    }

    std::string accountsStrJson;
    std::string line;
    while(std::getline(file, line)){
        accountsStrJson += line + '\n';
    }
    file.close();
    return json::parse(accountsStrJson);
}

void AccountsManager::loadAccountsFromFile(const fs::path& filepath) {
    json accountsJson = readAccountsFromFile(filepath);

    accounts.clear();
    for(auto account : accountsJson["accounts"]){
        accounts.push_back(Account(account));
    }

    selectedAccountIndex = -1;
    if(accountsJson.contains("selected")){
        selectedAccountIndex = accountsJson["selected"];
    }
}

Account* AccountsManager::getSelectedAccount() {
    if (selectedAccountIndex == -1 or selectedAccountIndex >= accounts.size()) return nullptr;
    return &accounts[selectedAccountIndex];
}

std::vector<Account> AccountsManager::getAccounts(){
    return accounts;
}

void AccountsManager::selectAccount(int index) {
    json accountsJson = readAccountsFromFile(filepath);
    accountsJson["selected"] = index;

    std::ofstream file(filepath);
    if(!file.is_open()){
        qCritical() << "Cannot select account to file " + filepath.string();
        return;
    }

    std::string accountsStrJson = accountsJson.dump();
    file.write(accountsStrJson.c_str(), accountsStrJson.length());
    file.close();
}