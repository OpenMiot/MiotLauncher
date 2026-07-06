#include "account.h"

Account::Account(json account) {
    if(account.contains("type")){
        type = QString::fromStdString(account["type"].get<std::string>());
    }
    if(account.contains("username")){
        username = QString::fromStdString(account["username"].get<std::string>());
    }
}
QString Account::getType() const{
    return type;
}
QString Account::getUsername() const{
    return username;
}
