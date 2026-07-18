#ifndef MINECRAFTLAUNCHER_H
#define MINECRAFTLAUNCHER_H

#include <filesystem>
#include <QProcess>
#include <QObject>
#include <nlohmann/json.hpp>

using json = nlohmann::json;
namespace fs = std::filesystem;

class MinecraftLauncher
{
public:
    MinecraftLauncher(fs::path instancePath, QObject *parent = nullptr);
    QProcess *launchMinecraft();
    QStringList jvmArguments();
    QStringList gameArguments();

private:
    fs::path instancePath;
    fs::path versionPath;
    fs::path minecraftPath;
    QObject *parent;
    json versionJson;
};

#endif // MINECRAFTLAUNCHER_H
