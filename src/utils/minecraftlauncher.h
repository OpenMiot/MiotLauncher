#ifndef MINECRAFTLAUNCHER_H
#define MINECRAFTLAUNCHER_H

#include <filesystem>
#include <QProcess>
#include <QObject>

namespace fs = std::filesystem;

class MinecraftLauncher
{
public:
    MinecraftLauncher(fs::path instancePath, QObject *parent = nullptr);
    QProcess *launchMinecraft();

private:
    fs::path instancePath;
    fs::path versionPath;
    fs::path minecraftPath;
    QObject *parent;
};

#endif // MINECRAFTLAUNCHER_H
