#include "createinstancewindow.h"
#include "ui_createinstancewindow.h"
#include "version.h"
#include <QDebug>
#include <QFile>
#include <JlCompress.h>
#include <quazip.h>
#include <quazipfileinfo.h>
#include "../../network/downloader.h"
#include "../../core/json_overloads.h"
#include "../visuals/fluent.h"

#define VERSIONS_MANIFEST_URL "https://piston-meta.mojang.com/mc/game/version_manifest_v2.json"

CreateInstanceWindow::CreateInstanceWindow(const fs::path& appdata, DownloaderProgressDialog* downloaderProgressDialog, QSystemTrayIcon *trayIcon, QPointer<MainWindow> parent)
    : QDialog(parent)
    , ui(new Ui::CreateInstanceWindow)
    , appdata(appdata)
    , downloaderProgressDialog(downloaderProgressDialog)
    , trayIcon(trayIcon)
    , mainWindow(parent){
    ui->setupUi(this);
    ui->versionsTableWidget->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    this->setWindowTitle(QString("Создание сборки - Miot Launcher ") + PROJECT_VERSION_STR);

    applyFluent(this, nullptr, QColor(20, 20, 20, 120), {});

    downloaderProgressDialog->getDownloader()->startDownload(
        QUrl(VERSIONS_MANIFEST_URL),
        [this](const QByteArray& data){
            versionsManifest = json::parse(QString::fromUtf8(data).toStdString());
            ui->versionsTableWidget->setRowCount(versionsManifest["versions"].size());
            int index = 0;
            for(auto version : versionsManifest["versions"]){
                versions[version["id"]] = version;
                versions[version["id"]]["index"] = index;
                ui->versionsTableWidget->setItem(index, 0, new QTableWidgetItem(QString::fromStdString(version["id"].get<std::string>())));
                ui->versionsTableWidget->setItem(index, 1, new QTableWidgetItem(QString::fromStdString(version["type"].get<std::string>())));
                ui->versionsTableWidget->setItem(index, 2, new QTableWidgetItem(QString::fromStdString(version["releaseTime"].get<std::string>())));
                index++;
            }
            selectedVersion = versions[versionsManifest["latest"]["release"]];
            ui->instanceNameLineEdit->setPlaceholderText(QString::fromStdString(selectedVersion["id"].get<std::string>()));
            ui->versionsTableWidget->selectRow(0);
        },
        [](QString errorString){
            qDebug() << "Ошибка скачивания " << errorString;
        }
    );
}

CreateInstanceWindow::~CreateInstanceWindow(){
    delete ui;
}

void CreateInstanceWindow::on_versionsTableWidget_itemSelectionChanged(){
    selectedVersion = versionsManifest["versions"][ui->versionsTableWidget->currentRow()];
    ui->instanceNameLineEdit->setPlaceholderText(QString::fromStdString(selectedVersion["id"].get<std::string>()));
}


void CreateInstanceWindow::on_buttonBox_accepted(){
    fs::path instancesPath = appdata / "instances";
    if(!fs::exists(instancesPath)){
        fs::create_directories(instancesPath);
    }
    fs::path instancePath = instancesPath / selectedVersion["id"].get<std::string>();
    if(fs::exists(instancePath)){
        unsigned int i = 0;
        while(fs::exists(instancePath)){
            i++;
            instancePath = instancesPath / (selectedVersion["id"].get<std::string>() + "_duplicate" + std::to_string(i));
        }
    }
    fs::path versionPath = instancePath / "version";
    fs::path minecraftPath = instancePath / ".minecraft";
    fs::create_directory(instancePath);
    fs::create_directory(versionPath);
    fs::create_directory(minecraftPath);

    Downloader* downloader = downloaderProgressDialog->getDownloader();
    MainWindow *_mainWindow = mainWindow;
    QSystemTrayIcon *_trayIcon = trayIcon;
    connect(downloader, &Downloader::allDownloadsFinished, mainWindow, [_mainWindow, _trayIcon, versionPath](){
        _trayIcon->showMessage(
            "Установщик сборки",
            "Скачивания завершены",
            QSystemTrayIcon::Information,
            2000
        );

        QFile file(versionPath / "version.json");
        if(!file.open(QIODevice::ReadOnly)){
            qCritical() << "Cannot open " + (versionPath / "version.json").string();
            return;
        }
        QString versionMetaStr = file.readAll();
        file.close();
        json versionMeta = json::parse(versionMetaStr.toStdString());

        QString jreVersion = QString::number(versionMeta["javaVersion"]["majorVersion"].get<int>());
        QString jreZipPath = QString::fromStdString((versionPath / "jre.zip").string());
        JlCompress::extractDir(jreZipPath, QString::fromStdString((versionPath).string()));
        QStringList fileList = JlCompress::getFileList(jreZipPath);
        if(!fileList.length()){
            return _trayIcon->showMessage(
                "Установщик сборки",
                "Java не скачан",
                QSystemTrayIcon::MessageIcon::Critical,
                2000
            );
        }
        fs::rename(versionPath / fileList[0].toStdString(), versionPath / "jre");
        qDebug() << "Распаковано";
        fs::remove(jreZipPath.toStdString());


        for(auto library : versionMeta["libraries"]){
            if(library["downloads"].contains("classifiers") && library["natives"].contains(QGuiApplication::platformName().toStdString()) && library["downloads"]["classifiers"].contains(library["natives"][QGuiApplication::platformName().toStdString()].get<std::string>())){
                auto classifier = library["downloads"]["classifiers"][library["natives"][QGuiApplication::platformName().toStdString()]];
                fs::path libraryPath = versionPath / "libraries" / classifier["path"].get<std::string>();
                QuaZip zip(QString::fromStdString(libraryPath.string()));
                if (!zip.open(QuaZip::mdUnzip)) {
                    continue;
                }
                QStringList filesToExtract;
                QStringList extractExclude = library["extract"]["exclude"].get<QStringList>();
                for(bool more = zip.goToFirstFile(); more; more = zip.goToNextFile()) {
                    QuaZipFileInfo64 info;
                    if(zip.getCurrentFileInfo(&info)){
                        if(!extractExclude.contains(info.name)){
                            filesToExtract.append(info.name);
                        }
                    }
                }
                zip.close();
                for(auto &filename : filesToExtract){
                    JlCompress::extractFile(zip, filename, QString::fromStdString((versionPath / "jre" / "bin" / filename.toStdString()).string()));
                }
            }
        }

        if (_mainWindow) {
            QMetaObject::invokeMethod(_mainWindow, &MainWindow::updateInstances, Qt::QueuedConnection);
        }
    }, Qt::QueuedConnection);

    downloader->startDownload(
        QUrl(QString::fromStdString(selectedVersion["url"].get<std::string>())),
        [downloader, versionPath](const QByteArray &data){
            QFile file(versionPath / "version.json");
            if(!file.open(QIODevice::WriteOnly)){
                qCritical() << "Cannot download version.json to " + (versionPath / "version.json").string();
                return;
            }
            file.write(data);
            file.flush();
            file.close();
            json versionMeta = json::parse(QString::fromUtf8(data).toStdString());
            downloader->startDownload(
                QUrl(QString::fromStdString(versionMeta["assetIndex"]["url"].get<std::string>())),
                [downloader, versionPath, versionMeta](const QByteArray &data){
                    std::string assetsMetaStr = QString::fromUtf8(data).toStdString();
                    json assetsMeta = json::parse(assetsMetaStr);
                    QString assetsId = QString::fromStdString(versionMeta["assetIndex"]["id"].get<std::string>());
                    fs::create_directories(versionPath / "assets" / "indexes");
                    QFile assetsIndexFile(QString::fromStdString((versionPath / "assets" / "indexes" / (assetsId.toStdString() + ".json")).string()));
                    if(assetsIndexFile.open(QIODevice::WriteOnly)){
                        assetsIndexFile.write(data);
                        assetsIndexFile.flush();
                        assetsIndexFile.close();
                    }
                    downloader->startDownload(QString::fromStdString(versionMeta["downloads"]["client"]["url"].get<std::string>()), QString::fromStdString((versionPath / "minecraftClient.jar").string()));
                    QString jreVersion = QString::number(versionMeta["javaVersion"]["majorVersion"].get<int>());
                    QString jreZipPath = QString::fromStdString((versionPath / "jre.zip").string());
                    downloader->startDownload(QString("https://api.adoptium.net/v3/binary/latest/%1/ga/windows/x64/jre/hotspot/normal/eclipse").arg(jreVersion), jreZipPath);
                    fs::create_directory(versionPath / "libraries");
                    QString libraryUrl;
                    fs::path libraryPath;
                    for(auto library : versionMeta["libraries"]){
                        if(library["downloads"].contains("artifact")){
                            auto artifact = library["downloads"]["artifact"];
                            libraryUrl = QString::fromStdString(artifact["url"].get<std::string>());
                            libraryPath = versionPath / "libraries" / artifact["path"].get<std::string>();
                            if(libraryPath.has_parent_path()){
                                fs::create_directories(libraryPath.parent_path());
                            }
                            downloader->startDownload(libraryUrl, QString::fromStdString(libraryPath.string()));
                        }
                        if(library["downloads"].contains("classifiers") && library["natives"].contains(QGuiApplication::platformName().toStdString()) && library["downloads"]["classifiers"].contains(library["natives"][QGuiApplication::platformName().toStdString()].get<std::string>())){
                            auto classifier = library["downloads"]["classifiers"][library["natives"][QGuiApplication::platformName().toStdString()]];
                            libraryUrl = QString::fromStdString(classifier["url"].get<std::string>());
                            libraryPath = versionPath / "libraries" / classifier["path"].get<std::string>();
                            if(libraryPath.has_parent_path()){
                                fs::create_directories(libraryPath.parent_path());
                            }
                            downloader->startDownload(libraryUrl, QString::fromStdString(libraryPath.string()));
                        }
                    }
                    fs::create_directory(versionPath / "assets");
                    for(auto asset : assetsMeta["objects"].items()){
                        QString hash = QString::fromStdString(asset.value()["hash"].get<std::string>());
                        fs::path assetPath = versionPath / "assets";
                        if(assetsId == "legacy"){
                            assetPath /= asset.key();
                        }else{
                            assetPath /= "objects";
                            assetPath /= hash.left(2).toStdString();
                            assetPath /= hash.toStdString();
                        }
                        if(!fs::exists(assetPath.parent_path())){
                            fs::create_directories(assetPath.parent_path());
                        }
                        downloader -> startDownload(QString("https://resources.download.minecraft.net/") + hash.left(2) + "/" + hash, QString::fromStdString(assetPath.string()));
                    }
                },
                [](QString errorString){
                    qDebug() << "Ошибка скачивания " << errorString;
                }
            );
        },
        [](QString errorString){
            qDebug() << "Ошибка скачивания " << errorString;
        }
    );
}

