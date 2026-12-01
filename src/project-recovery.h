#pragma once
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QVersionNumber>
#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <cmath>
#include "projects.h"
#include "model.h"

struct PotatoProjectSupport {int schema=1,pattern=0,dynamic=0;};
inline PotatoProjectSupport potatoProjectSupport(const QString &version){
    const auto v=QVersionNumber::fromString(version);
    if(v>=QVersionNumber(0,9,15))return {5,32,7};
    if(v>=QVersionNumber(0,9,14))return {4,27,2};
    if(v>=QVersionNumber(0,9,13))return {3,26,2};
    if(v>=QVersionNumber(0,9,1))return {3,22,2};
    if(v>=QVersionNumber(0,9,0))return {2,22,2};
    if(v>=QVersionNumber(0,8,8))return {1,18,2};
    if(v>=QVersionNumber(0,8,7))return {1,15,2};
    if(v>=QVersionNumber(0,8,1))return {1,13,2};
    if(v>=QVersionNumber(0,8,0))return {1,13};
    if(v>=QVersionNumber(0,7,0))return {1,12};
    if(v>=QVersionNumber(0,6,0))return {1,8};
    if(v>=QVersionNumber(0,5,0))return {1,4};
    if(v>=QVersionNumber(0,2,0))return {1,1};
    return {1,0};
}
inline bool potatoProjectCompatible(const QString &path,PotatoProjectSupport support){
    QFile file(path);if(!file.open(QIODevice::ReadOnly))return false;
    const auto object=QJsonDocument::fromJson(file.readAll()).object();const int schema=object["version"].toInt();
    QString error;if(!Scene::validateDocument(object,QFileInfo(path).absolutePath(),error))return false;
    if(schema<1||schema>support.schema||!object["surfaces"].isArray())return false;
    const auto format=object["format"].toString();if(format!="PotatoMapper"&&format!="HomeMapper")return false;
    for(const auto &value:object["surfaces"].toArray()){const double id=value.toObject()["pattern"].toDouble();if(id>support.pattern)return false;}
    const double effect=object["dynamic"].toObject()["effect"].toDouble();if(!std::isfinite(effect)||effect<0||effect!=std::floor(effect)||effect>support.dynamic)return false;
    return true;
}
inline QString potatoRecoveryProject(const QString &path,const QString &runtimeVersion){
    const auto support=potatoProjectSupport(runtimeVersion);
    if(potatoProjectCompatible(path,support))return path;
    const QFileInfo project(path);const auto prefix=project.fileName()+".v";
    const QRegularExpression suffix(QStringLiteral("^[1-9][0-9]*-(?:recovery|[0-9a-f]{64})\\.pmap$"));
    // A second upgrade can retain a newer, hash-named copy. Prefer the newest
    // compatible app-created recovery, including that collision-safe form.
    for(const auto &file:project.dir().entryInfoList(QDir::Files,QDir::Time)){
        const auto name=file.fileName();if(!name.startsWith(prefix)||!suffix.match(name.mid(prefix.size())).hasMatch())continue;
        if(potatoProjectCompatible(file.absoluteFilePath(),support))return file.absoluteFilePath();
    }
    return {};
}
