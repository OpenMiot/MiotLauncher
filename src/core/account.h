#ifndef ACCOUNT_H
#define ACCOUNT_H

#include <QString>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

class Account
{
public:
    Account(json account);
    QString getType() const;
    QString getPlayerName() const;

private:
    QString type;
    QString playerName;
};

#endif // ACCOUNT_H
