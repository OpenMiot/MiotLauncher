#include "createinstancewindow.h"
#include "ui_createinstancewindow.h"
#include "version.h"
#include <QDebug>
#include <JlCompress.h>
#include <fstream>

#define VERSIONS_MANIFEST_URL "https://piston-meta.mojang.com/mc/game/version_manifest_v2.json"

CreateInstanceWindow::CreateInstanceWindow(const fs::path& appdata, Downloader* downloader, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::CreateInstanceWindow)
    , appdata(appdata)
    , downloader(downloader){
    ui->setupUi(this);
    ui->versionsTableWidget->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    this->setWindowTitle(QString("Создание сборки - Miot Launcher ") + PROJECT_VERSION_STR);

    QNetworkReply *reply = downloader->getManager()->get(QNetworkRequest(QUrl(VERSIONS_MANIFEST_URL)));

    QObject::connect(reply, &QNetworkReply::finished, [this, reply]() {
        if (reply->error() == QNetworkReply::NoError) {
            versionsManifest = json::parse(QString::fromUtf8(reply->readAll()).toStdString());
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
        } else {
            qDebug() << "Ошибка скачивания " << reply->errorString();
        }
        reply->deleteLater();
    });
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

    QNetworkReply *reply = downloader->getManager()->get(QNetworkRequest(QUrl(QString::fromStdString(selectedVersion["url"].get<std::string>()))));

    QObject *parent = this->parent();
    Downloader* downloader = this->downloader;
    connect(reply, &QNetworkReply::finished, [downloader, parent, versionPath, reply]() {
        if (reply->error() == QNetworkReply::NoError) {
            std::string versionMetaStr = QString::fromUtf8(reply->readAll()).toStdString();
            std::ofstream file(versionPath / "version.json");
            if(!file.is_open()){
                qCritical() << "Cannot select account to file " + (versionPath / "version.json").string();
                return;
            }
            file.write(versionMetaStr.c_str(), versionMetaStr.length());
            file.close();
            json versionMeta = json::parse(versionMetaStr);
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

            connect(downloader, &Downloader::allDownloadsFinished, parent, [versionPath, jdkLatestZipPath, jdkArchiveZipPath](){
                QuaZip zip(QString::fromStdString((versionPath / "jdkLatest.zip").string()));
                if (!zip.open(QuaZip::mdUnzip)) {
                    zip.close();
                    JlCompress::extractDir(jdkArchiveZipPath, QString::fromStdString((versionPath).string()));
                    QStringList fileList = JlCompress::getFileList(jdkArchiveZipPath);
                    fs::rename(versionPath / fileList[0].toStdString(), versionPath / "jdk");
                }else{
                    zip.close();
                    JlCompress::extractDir(jdkLatestZipPath, QString::fromStdString((versionPath).string()));
                    QStringList fileList = JlCompress::getFileList(jdkLatestZipPath);
                    fs::rename(versionPath / QString::fromStdString(fileList[0].toStdString()).chopped(1).toStdString(), versionPath / "jdk");
                }
                qDebug() << "Распаковано";
                fs::remove(jdkLatestZipPath.toStdString());
                fs::remove(jdkArchiveZipPath.toStdString());
            });
        } else {
            qDebug() << "Ошибка скачивания " << reply->errorString();
        }
        reply->deleteLater();
    });
}

