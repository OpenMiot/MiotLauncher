#include "minecraftlauncher.h"
#include <fstream>
#include <QDebug>
#include <QStringDecoder>
#include <exception>
#include <nlohmann/json.hpp>
#include "version.h"

using json = nlohmann::json;

MinecraftLauncher::MinecraftLauncher(fs::path instancePath, QObject *parent)
    : instancePath(instancePath)
    , parent(parent){
    versionPath = instancePath / "version";
    minecraftPath = instancePath / ".minecraft";
}

QProcess *MinecraftLauncher::launchMinecraft(){
    std::ifstream file(versionPath / "version.json");
    if(!file.is_open()){
        qCritical() << "Cannot open version.json " + (versionPath / "version.json").string();
        throw new std::exception();
    }

    std::string versionStrJson;
    std::string line;
    while(std::getline(file, line)){
        versionStrJson += line + '\n';
    }
    file.close();
    json versionJson = json::parse(versionStrJson);

    QProcess *process = new QProcess(parent);
    QString program = QString::fromStdString((versionPath / "jdk" / "bin" / "java.exe").string());
    QStringList arguments;
    arguments << "-Dminecraft.launcher.brand=MiotLauncher";
    arguments << QString("-Dminecraft.launcher.version=") + PROJECT_VERSION_STR;
    //arguments << "--sun-misc-unsafe-memory-access=allow";
    arguments << "--enable-native-access=ALL-UNNAMED";
    arguments << "-Dfile.encoding=UTF-8";
    arguments << "-cp";
    QStringList classPath;
    for(auto library : versionJson["libraries"]){
        classPath.append(QString::fromStdString((versionPath / "libraries" / library["downloads"]["artifact"]["path"].get<std::string>()).string()));
    }
    classPath.append(QString::fromStdString((versionPath / "minecraftClient.jar").string()));
    arguments << classPath.join(";");
    arguments << QString::fromStdString(versionJson["mainClass"].get<std::string>());
    arguments << "--version";
    arguments << QString::fromStdString(versionJson["id"].get<std::string>());
    arguments << "--accessToken";
    arguments << "null";
    arguments << "--username";
    arguments << "mrybs";
    arguments << "--gameDir";
    arguments << QString::fromStdString(minecraftPath.string());
    arguments << "--assetsDir";
    arguments << QString::fromStdString((versionPath / "assets").string());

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