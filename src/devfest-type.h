#pragma once
#include <QFontDatabase>
#include <QFontMetricsF>
#include <QImage>
#include <QPainter>
#include <QStringList>
#include <array>

namespace PotatoDevfestType {
inline constexpr int width=1024,rowHeight=64,rows=12;
struct Atlas {QImage mask;std::array<float,rows> ratios{};};

inline QString family(){
    static const QString name=[] {
        const int id=QFontDatabase::addApplicationFont(QStringLiteral(":/assets/fonts/GoogleSans.ttf"));
        const auto names=QFontDatabase::applicationFontFamilies(id);
        return names.isEmpty()?QStringLiteral("Segoe UI"):names.front();
    }();
    return name;
}

// Only the event artwork uses this font. App controls and saved text stay intact.
inline Atlas make(const QString &title){
    QStringList lines=title.left(2048).split(QChar('/'),Qt::SkipEmptyParts);
    if(lines.size()==1&&lines.front().contains(QChar('\n')))lines=lines.front().split(QChar('\n'),Qt::SkipEmptyParts);
    for(auto &line:lines)line=line.simplified().left(16);
    lines.removeAll(QString());
    if(lines.isEmpty())lines={QStringLiteral("DevFest"),QStringLiteral("2026")};
    if(lines[0]==QStringLiteral("DEVFEST"))lines[0]=QStringLiteral("DevFest");
    QStringList labels{lines[0],lines.size()>1?lines[1]:QString(),QStringLiteral("Toronto"),
        QStringLiteral("Build. Secure. Scale."),QStringLiteral("NEXT"),QStringLiteral("LINES"),
        QStringLiteral("CODE"),QStringLiteral("BUILD"),QStringLiteral("SHIP"),
        QStringLiteral("Google Developer Groups"),QStringLiteral("DevFest 2026"),QStringLiteral("{ }")};
    QImage raster(width,rowHeight*rows,QImage::Format_RGB32);raster.fill(Qt::black);
    QPainter painter(&raster);painter.setRenderHint(QPainter::TextAntialiasing);painter.setPen(Qt::white);
    QFont font(family());font.setPixelSize(48);font.setWeight(QFont::DemiBold);
    font.setHintingPreference(QFont::PreferNoHinting);painter.setFont(font);
    const QFontMetricsF metrics(font);Atlas result;
    for(int row=0;row<rows;++row){
        result.ratios[row]=float(metrics.horizontalAdvance(labels[row])/rowHeight);
        painter.drawText(QRectF(0,row*rowHeight,width,rowHeight),Qt::AlignCenter,labels[row]);
    }
    painter.end();result.mask=raster.convertToFormat(QImage::Format_Grayscale8);return result;
}
}
