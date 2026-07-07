#include "account.h"

Account::Account(json account) {
    if(account.contains("type")){
        type = QString::fromStdString(account["type"].get<std::string>());
    }
    if(account.contains("playerName")){
        playerName = QString::fromStdString(account["playerName"].get<std::string>());
    }
}
QString Account::getType() const{
    return type;
}
QString Account::getPlayerName() const{
    return playerName;
}
