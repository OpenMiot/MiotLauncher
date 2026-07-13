#include "createinstancewindow.h"
#include "ui_createinstancewindow.h"
#include "version.h"
#include <QDebug>
#include <QFile>
#include <JlCompress.h>
#include "../../network/downloader.h"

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
            "Miot Launcher",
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

        QString jdkVersion = QString::number(versionMeta["javaVersion"]["majorVersion"].get<int>());
        QString jdkLatestZipPath = QString::fromStdString((versionPath / "jdkLatest.zip").string());
        QString jdkArchiveZipPath = QString::fromStdString((versionPath / "jdkArchive.zip").string());
        QuaZip zip(jdkLatestZipPath);
        if (!zip.open(QuaZip::mdUnzip)) {
            zip.close();
            JlCompress::extractDir(jdkArchiveZipPath, QString::fromStdString((versionPath).string()));
            QStringList fileList = JlCompress::getFileList(jdkArchiveZipPath);
            qDebug() << fileList[0];
            fs::rename(versionPath / fileList[0].toStdString(), versionPath / "jdk");
        }else{
            zip.close();
            JlCompress::extractDir(jdkLatestZipPath, QString::fromStdString((versionPath).string()));
            QStringList fileList = JlCompress::getFileList(jdkLatestZipPath);
            qDebug() << fileList[0];
            fs::rename(versionPath / QString::fromStdString(fileList[0].toStdString()).chopped(1).toStdString(), versionPath / "jdk");
        }
        qDebug() << "Распаковано";
        fs::remove(jdkLatestZipPath.toStdString());
        fs::remove(jdkArchiveZipPath.toStdString());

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
                    downloader->startDownload(QString::fromStdString(versionMeta["downloads"]["client"]["url"].get<std::string>()), QString::fromStdString((versionPath / "minecraftClient.jar").string()));
                    QString jdkVersion = QString::number(versionMeta["javaVersion"]["majorVersion"].get<int>());
                    QString jdkLatestZipPath = QString::fromStdString((versionPath / "jdkLatest.zip").string());
                    QString jdkArchiveZipPath = QString::fromStdString((versionPath / "jdkArchive.zip").string());
                    downloader->startDownload(QString("https://download.oracle.com/java/") + jdkVersion + "/latest/jdk-" + jdkVersion + "_windows-x64_bin.zip", jdkLatestZipPath);
                    downloader->startDownload(QString("https://download.oracle.com/java/") + jdkVersion + "/archive/jdk-" + jdkVersion + "_windows-x64_bin.zip", jdkArchiveZipPath);
                    fs::create_directory(versionPath / "libraries");
                    for(auto library : versionMeta["libraries"]){
                        auto artifact = library["downloads"]["artifact"];
                        QString libraryUrl = QString::fromStdString(artifact["url"].get<std::string>());
                        fs::path libraryPath = versionPath / "libraries" / artifact["path"].get<std::string>();
                        if(libraryPath.has_parent_path()){
                            fs::create_directories(libraryPath.parent_path());
                        }
                        downloader->startDownload(libraryUrl, QString::fromStdString(libraryPath.string()));
                    }
                    fs::create_directory(versionPath / "assets");
                    for(auto asset : assetsMeta["objects"].items()){
                        fs::path assetPath = versionPath / "assets" / asset.key();
                        QString hash = QString::fromStdString(asset.value()["hash"].get<std::string>());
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

