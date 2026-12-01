#include "model.h"
#include "canvas.h"
#include "devfest-route.h"
#include <QApplication>
#include <QSurfaceFormat>
#include <QTimer>
#include <QDir>
#include <QPainter>
#include <QFile>
#include <cstdio>
int main(int argc,char **argv){
    QSurfaceFormat format;format.setVersion(3,3);format.setProfile(QSurfaceFormat::CoreProfile);QSurfaceFormat::setDefaultFormat(format);
    QApplication app(argc,argv);if(app.arguments().size()!=2)return 2;const QString destination=app.arguments()[1];if(!QDir().mkpath(destination))return 2;
    Scene scene;scene.outputSize={1920,1080};scene.add();scene.surfaces[0].corners={{0,0},{1,0},{1,1},{0,1}};
    Canvas output(&scene,false);output.resize(640,360);output.show();
    QTimer::singleShot(600,&output,[&]{
        if(!output.graphicsReady){fprintf(stderr,"%s\n",output.graphicsError.toUtf8().constData());app.exit(2);return;}
        for(int id=0;id<potatoPatterns().size();++id){scene.setPattern(0,id);auto &s=scene.surfaces[0];s.patternPlaying=false;s.patternPhase=id==sleighFlightPattern?12:id==28?30:id==29?25:id==30?18.5:id==31?6:id==32?17:8;scene.touch(true);
            const auto frame=output.grabFramebuffer().scaled(320,180,Qt::IgnoreAspectRatio,Qt::SmoothTransformation);
            if(frame.isNull()||!frame.save(QDir(destination).filePath(QString("pattern-%1.png").arg(id)))){app.exit(2);return;}}
        const auto blackPath=QDir(destination).filePath("route-background.png");QImage black(2,2,QImage::Format_RGB32);black.fill(Qt::black);black.save(blackPath);scene.setPattern(0,0);scene.assignMedia(0,blackPath);
        for(const auto &entry:devfestEntries)if(entry.routed){auto settings=scene.dynamic;settings.effect=entry.id;settings.members={scene.surfaces[0].routeUid};settings.actorSize=240;settings.playing=false;scene.setDynamic(settings);const auto route=PotatoDynamic::DevFest::makeRoute(settings,scene.dynamicSurfaces);scene.setDynamicTime(route.visits.isEmpty()?1:(route.visits[0].arriveEnd+route.visits[0].holdEnd)*.5);
            const auto raw=output.grabFramebuffer().convertToFormat(QImage::Format_RGB32);QRect lit;for(int y=0;y<raw.height();++y)for(int x=0;x<raw.width();++x){const auto c=raw.pixel(x,y);if(qMax(qRed(c),qMax(qGreen(c),qBlue(c)))>16)lit=lit.united(QRect(x,y,1,1));}
            if(entry.id==3){const int half=qRound(raw.width()*240.0/1920.0*1.1);lit=QRect(raw.width()/2-half,raw.height()/2-half,half*2,half*2);} const auto cropped=lit.isEmpty()?raw:raw.copy(lit.adjusted(-12,-12,12,12).intersected(raw.rect()));QImage image(320,180,QImage::Format_RGB32);image.fill(Qt::black);QPainter painter(&image);const auto fitted=cropped.scaled(300,160,Qt::KeepAspectRatio,Qt::SmoothTransformation);painter.drawImage((320-fitted.width())/2,(180-fitted.height())/2,fitted);painter.end();if(!image.save(QDir(destination).filePath(QString("pattern-%1.png").arg(devfestCatalogKey(entry))))){app.exit(2);return;}}
        QFile::remove(blackPath);fprintf(stdout,"Native thumbnails: %lld plus five routes\n",static_cast<long long>(potatoPatterns().size()));app.exit(0);
    });return app.exec();
}
