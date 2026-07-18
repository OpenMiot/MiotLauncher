#ifndef JSON_OVERLOADS_H
#define JSON_OVERLOADS_H

#include <nlohmann/json.hpp>
#include <QStringList>
#include <QString>

namespace nlohmann {
    void from_json(const json& j, QString& string){
        string.clear();
        string = QString::fromStdString(j.get<std::string>());
    }

    void from_json(const json& j, QStringList& qlist){
        qlist.clear();
        for(const auto& element : j){
            qlist.append(QString::fromStdString(element.get<std::string>()));
        }
    }
}

#endif // JSON_OVERLOADS_H
