#include "minecraftlauncher.h"
#include <QDebug>
#include <QStringDecoder>
#include <exception>
#include <QFile>
#include <QGuiApplication>
#include <QRegularExpression>
#include <QHash>
#include <QDir>

MinecraftLauncher::MinecraftLauncher(fs::path instancePath, QObject *parent)
    : instancePath(instancePath)
    , parent(parent){
    versionPath = instancePath / "version";
    minecraftPath = instancePath / ".minecraft";
    QFile file(versionPath / "version.json");
    if(!file.open(QIODevice::ReadOnly)){
        qCritical() << "Cannot open " + (versionPath / "version.json").string();
        throw new std::exception();
    }
    versionJson = json::parse(file.readAll());
    file.close();
}

QString templater(QString templateStr, const QHash<QString, QString>& variables) {
    static const QRegularExpression re(R"(\$\{([^}]+)\})");

    int offset = 0;
    QRegularExpressionMatchIterator i = re.globalMatch(templateStr);

    while (i.hasNext()) {
        QRegularExpressionMatch match = i.next();
        QString key = match.captured(1);

        if (variables.contains(key)) {
            QString value = variables.value(key);
            templateStr.replace(match.capturedStart() + offset, match.capturedLength(), value);
            offset += (value.length() - match.capturedLength());
        }
    }

    return templateStr;
}


char compareVersions(QString version1, QString version2){
    if(version1 == version2) return 0;

    QStringList version1D = version1.split(".");
    QStringList version2D = version2.split(".");

    if(version1D.length() > version2D.length()) return 1;
    if(version1D.length() < version2D.length()) return 2;

    for(int index = 0; index < version1D.length(); index++){
        if(version1D[index].toInt() > version2D[index].toInt()) return 1;
        if(version1D[index].toInt() < version2D[index].toInt()) return 2;
    }
    return 0;
}

QStringList MinecraftLauncher::jvmArguments(){
    if(!versionJson.contains("arguments")) return {"-cp"};

    QStringList arguments;

    auto checkRules = [](json::array_t rules){
        for(const auto &rule : rules){
            if(rule.contains("os") && rule["os"].contains("name") && rule["os"]["name"].get<std::string>() == QGuiApplication::platformName()){
                if(!rule.contains("versionRange")){
                    return rule["action"].get<std::string>() == "allow";
                }
                bool hasMaxLimit = rule["versionRange"].contains("max");
                bool hasMinLimit = rule["versionRange"].contains("min");
                QString minVersion = hasMinLimit ? QString::fromStdString(rule["versionRange"]["min"].get<std::string>()) : "";
                QString maxVersion = hasMaxLimit ? QString::fromStdString(rule["versionRange"]["max"].get<std::string>()) : QString(256, '.');
                QString currentVersion = QSysInfo::kernelVersion();
                if (compareVersions(currentVersion, minVersion) != 2 && compareVersions(currentVersion, maxVersion) != 1){
                    return rule["action"].get<std::string>() == "allow";
                }else continue;
            }else if(rule.contains("os") && rule.contains("arch") && rule["os"]["arch"].get<std::string>() == QSysInfo::currentCpuArchitecture()){
                return rule["action"].get<std::string>() == "allow";
            }
        }
        return false;
    };

    if(versionJson["arguments"].contains("default-user-jvm")){
        for(const auto &argument : versionJson["arguments"]["default-user-jvm"]){
            if(argument.contains("rules")){
                if(checkRules(argument["rules"])){
                    for(const auto &value: argument["value"]){
                        arguments << QString::fromStdString(value.get<std::string>());
                    }
                }
            }else{
                for(const auto &value: argument["value"]){
                    arguments << QString::fromStdString(value.get<std::string>());
                }
            }
        }
    }

    if(versionJson["arguments"].contains("jvm")){
        for(const auto &argument : versionJson["arguments"]["jvm"]){
            if(argument.is_string()){
                arguments << QString::fromStdString(argument.get<std::string>());
                continue;
            }

        }
    }

    return arguments;
}

QStringList MinecraftLauncher::gameArguments(){
    if(!versionJson.contains("minecraftArguments")) return {};

    QStringList arguments;

    QDir gameDirectory(QString::fromStdString(minecraftPath.string()));
    QDir assetsRoot(QString::fromStdString((versionPath / "assets").string()));

    QHash<QString, QString> variables = {
        {"auth_player_name", "mrybs"},
        {"version_name", QString::fromStdString(versionJson["id"].get<std::string>())},
        {"game_directory", gameDirectory.absolutePath()},
        {"assets_root", assetsRoot.absolutePath()},
        {"assets_index_name", QString::fromStdString(versionJson["assets"].get<std::string>())},
        {"auth_uuid", "00000000-0000-0000-0000-000000000000"},
        {"auth_access_token", "0"},
        {"user_type", "offline"},
        {"version_type", QString::fromStdString(versionJson["type"].get<std::string>())},
        {"user_properties", "{}"}
    };

    for(auto &argument : QString::fromStdString(versionJson["minecraftArguments"].get<std::string>()).split(" ")){
        arguments << templater(argument, variables);
    }

    //arguments << templater(QString::fromStdString(versionJson["minecraftArguments"].get<std::string>()), variables);

    return arguments;
}

QProcess *MinecraftLauncher::launchMinecraft(){
    QProcess *process = new QProcess(parent);
    QString program = QString::fromStdString((versionPath / "jre" / "bin" / "java.exe").string());
    QStringList arguments;
    /*arguments << "-Dminecraft.launcher.brand=MiotLauncher";
    arguments << QString("-Dminecraft.launcher.version=") + PROJECT_VERSION_STR;
    //arguments << "--sun-misc-unsafe-memory-access=allow";
    arguments << "--enable-native-access=ALL-UNNAMED";
    arguments << "-Dfile.encoding=UTF-8";
    arguments << "-cp";*/
    arguments.append(jvmArguments());
    QStringList classPath;
    for(auto library : versionJson["libraries"]){
        if(library["downloads"].contains("artifact")){
            classPath << QString::fromStdString((versionPath / "libraries" / library["downloads"]["artifact"]["path"].get<std::string>()).string());
        }
        /*if(library["downloads"].contains("classifiers") && library["natives"].contains(QGuiApplication::platformName().toStdString())){
            classPath << QString::fromStdString((versionPath / "libraries" / library["downloads"]["classifiers"][library["natives"][QGuiApplication::platformName().toStdString()].get<std::string>()]["path"].get<std::string>()).string());
        }*/
    }
    classPath << QString::fromStdString((versionPath / "minecraftClient.jar").string());
    arguments << "\"" + classPath.join(";") + "\"";
    arguments << QString::fromStdString(versionJson["mainClass"].get<std::string>());
    /*arguments << "--version";
    arguments << QString::fromStdString(versionJson["id"].get<std::string>());
    arguments << "--accessToken";
    arguments << "null";
    arguments << "--username";
    arguments << "mrybs";
    arguments << "--gameDir";
    arguments << QString::fromStdString(minecraftPath.string());
    arguments << "--assetsDir";
    arguments << QString::fromStdString((versionPath / "assets").string());*/
    arguments.append(gameArguments());

    QObject::connect(process, &QProcess::readyReadStandardOutput, [process]() {
        qDebug().noquote() << "Output:" << QString::fromLocal8Bit(process->readAllStandardOutput());
    });

    QObject::connect(process, &QProcess::readyReadStandardError, [process]() {
        qDebug() << "Error:" << QString::fromLocal8Bit(process->readAllStandardError());
    });

    QObject::connect(process, &QProcess::errorOccurred, process, [](QProcess::ProcessError error) {
        qCritical() << "Critical:" << error;
    });

    QObject::connect(process, &QProcess::finished, process, [process](int exitCode) {
        qDebug() << "Exit code:" << exitCode;
        process->deleteLater();
    });

    process->start(program, arguments);

    return process;
}