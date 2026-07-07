#ifndef ACCOUNTSMANAGER_H
#define ACCOUNTSMANAGER_H

#include <nlohmann/json.hpp>
#include <vector>
#include "../core/account.h"
#include <QString>
#include <filesystem>

using json = nlohmann::json;
namespace fs = std::filesystem;

class AccountsManager
{
public:
    AccountsManager();
    void loadAccountsFromFile(const fs::path& filepath);
    Account* getSelectedAccount();
    std::vector<Account> getAccounts();
    void selectAccount(int index);

protected:
    json readAccountsFromFile(const fs::path& filepath);

private:
    fs::path filepath;
    int selectedAccountIndex;
    std::vector<Account> accounts;
};

#endif // ACCOUNTSMANAGER_H
