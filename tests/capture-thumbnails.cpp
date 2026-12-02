#include "model.h"
#include "canvas.h"
#include "devfest-route.h"
#include <QApplication>
#include <QSurfaceFormat>
#include <QTimer>
#include <QDir>
#include <QPainter>
#include <QFile>
#include <QFileInfo>
#include <QCommandLineParser>
#include <QProcess>
#include <QEventLoop>
#include <cmath>
#include <cstdio>

struct MovieOptions {
    int film=0,fps=24,width=960;
    double seconds=0;
    QString movie,encoder,still;
    QSize size() const {return {width,width*9/16};}
};

static bool movieOptions(QApplication &app,MovieOptions &options){
    QCommandLineParser parser;
    parser.setApplicationDescription("Native DevFest preview export. A lone directory argument still captures all thumbnails.");
    parser.addHelpOption();
    parser.addOptions({{"film","Routed effect 3..7 or panel pattern 28..32.","id"},
        {"movie","Absolute MP4 output path.","path"},
        {"encoder","Absolute path to an existing FFmpeg with h264_mf.","path"},
        {"fps","Frames per second (1..60).","fps","24"},
        {"width","Output width (320..1920, multiple of 32); height is 9/16 of width.","pixels","960"},
        {"seconds","Capture this many seconds (up to 300); default is one complete native loop.","seconds"},
        {"still","Representative still path; default is the MP4 path with a .png extension.","path"}});
    parser.process(app);
    bool filmOk=false,fpsOk=false,widthOk=false,secondsOk=true;
    options.film=parser.value("film").toInt(&filmOk);options.fps=parser.value("fps").toInt(&fpsOk);options.width=parser.value("width").toInt(&widthOk);
    if(parser.isSet("seconds"))options.seconds=parser.value("seconds").toDouble(&secondsOk);
    options.movie=parser.value("movie");options.encoder=parser.value("encoder");
    options.still=parser.isSet("still")?parser.value("still"):QFileInfo(options.movie).dir().filePath(QFileInfo(options.movie).completeBaseName()+".png");
    if(!parser.positionalArguments().isEmpty()||!filmOk||(!isDevfestRoute(options.film)&&!isDevfestPattern(options.film))||
       !fpsOk||options.fps<1||options.fps>60||!widthOk||options.width<320||options.width>1920||options.width%32||
       !secondsOk||!std::isfinite(options.seconds)||options.seconds<0||options.seconds>300||(parser.isSet("seconds")&&options.seconds==0)||
       !QDir::isAbsolutePath(options.movie)||QFileInfo(options.movie).suffix().compare("mp4",Qt::CaseInsensitive)!=0||
       !QDir::isAbsolutePath(options.encoder)||!QFileInfo(options.encoder).isFile()||!QDir::isAbsolutePath(options.still)||
       options.still.compare(options.movie,Qt::CaseInsensitive)==0||options.movie.compare(options.encoder,Qt::CaseInsensitive)==0||
       options.still.compare(options.encoder,Qt::CaseInsensitive)==0){
        fprintf(stderr,"Invalid movie options. Use --help for the required paths and capture limits.\n");return false;
    }
    return QDir().mkpath(QFileInfo(options.movie).absolutePath())&&QDir().mkpath(QFileInfo(options.still).absolutePath());
}

static int exportMovie(Scene &scene,Canvas &output,const MovieOptions &options){
    const bool routed=isDevfestRoute(options.film);
    double period=potatoPatternPeriod(options.film),stillTime=options.film==28?30:options.film==29?10:options.film==30?18.5:options.film==31?6:17;
    scene.actorsPlaying=false;
    if(routed){
        // Keep the base black in memory; no temporary image sequence or media files.
        auto *base=scene.source({});base->image.fill(Qt::black);++base->revision;
        scene.add();scene.add();
        const QRectF panels[]={{.04,.29,.27,.61},{.365,.08,.27,.61},{.69,.23,.27,.61}};
        auto settings=scene.dynamic;settings.effect=options.film;settings.members.clear();settings.actorSize=240;settings.playing=false;
        for(int i=0;i<3;++i){const auto r=panels[i];auto &s=scene.surfaces[i];s.corners={r.topLeft(),r.topRight(),r.bottomRight(),r.bottomLeft()};s.patternPlaying=false;settings.members<<s.routeUid;}
        scene.setDynamic(settings);
        const auto route=PotatoDynamic::DevFest::makeRoute(scene.dynamic,scene.dynamicSurfaces);
        if(route.visits.isEmpty()||route.period<=0){fprintf(stderr,"The native route is empty.\n");return 2;}
        period=route.period;stillTime=(route.visits[0].arriveEnd+route.visits[0].holdEnd)*.5;
    }else{scene.setPattern(0,options.film);scene.surfaces[0].patternPlaying=false;}
    const double duration=options.seconds>0?options.seconds:period;
    if(!std::isfinite(duration)||duration<=0||duration>300){fprintf(stderr,"Capture exceeds the 300-second limit.\n");return 2;}
    const int frames=int(std::ceil(duration*options.fps));
    if(frames<1||frames>18000){fprintf(stderr,"Capture exceeds the 18000-frame limit.\n");return 2;}
    auto capture=[&](double time){
        if(routed)scene.setDynamicTime(time);else{scene.surfaces[0].patternPhase=time;output.update();}
        const auto raw=output.grabFramebuffer();if(raw.isNull())return QImage{};
        QImage image(options.size(),QImage::Format_RGB888);image.fill(Qt::black);
        QPainter painter(&image);painter.setRenderHint(QPainter::SmoothPixmapTransform);painter.drawImage(image.rect(),raw);painter.end();return image;
    };
    const auto still=capture(stillTime);
    if(still.isNull()||!still.save(options.still)){fprintf(stderr,"Could not save the representative still.\n");return 2;}
    QByteArray diagnostics;QProcess encoder;
    encoder.setStandardOutputFile(QProcess::nullDevice());
    auto drain=[&]{diagnostics+=encoder.readAllStandardError();if(diagnostics.size()>16384)diagnostics=diagnostics.right(16384);};
    QObject::connect(&encoder,&QProcess::readyReadStandardError,&encoder,drain);
    auto fail=[&](const char *message){
        if(encoder.state()!=QProcess::NotRunning){encoder.kill();encoder.waitForFinished(3000);}drain();
        fprintf(stderr,"%s\n%s\n%s\n",message,encoder.errorString().toUtf8().constData(),diagnostics.constData());return 2;
    };
    encoder.start(options.encoder,{"-hide_banner","-loglevel","error","-nostats","-y","-f","rawvideo","-pixel_format","rgb24",
        "-video_size",QString("%1x%2").arg(options.width).arg(options.size().height()),"-framerate",QString::number(options.fps),"-i","pipe:0",
        "-an","-vf","scale=in_range=pc:out_range=tv:out_color_matrix=bt709","-c:v","h264_mf","-profile:v","66","-b:v","2M",
        "-pix_fmt","yuv420p","-color_range","tv","-colorspace","bt709","-color_trc","bt709","-color_primaries","bt709","-movflags","+faststart",options.movie});
    if(!encoder.waitForStarted(10000))return fail("Could not start the existing encoder.");
    QElapsedTimer total;total.start();
    for(int frame=0;frame<frames;++frame){
        // Evenly sample the requested interval without duplicating its final frame.
        const auto image=capture(frame*duration/frames);
        if(image.isNull())return fail("The native framebuffer could not be captured.");
        QElapsedTimer deadline;deadline.start();
        for(qint64 sent=0;sent<image.sizeInBytes();){
            if(encoder.state()!=QProcess::Running)return fail("The encoder exited before receiving all frames.");
            const auto written=encoder.write(reinterpret_cast<const char *>(image.constBits())+sent,image.sizeInBytes()-sent);
            if(written<=0)return fail("Could not write a native frame to the encoder.");sent+=written;
            while(encoder.bytesToWrite()>0){
                encoder.waitForBytesWritten(250);drain();
                if(encoder.state()!=QProcess::Running)return fail("The encoder stopped while receiving a frame.");
                if(deadline.elapsed()>30000||total.elapsed()>600000)return fail("Timed out streaming native frames.");
            }
        }
        QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents);drain();
        if(total.elapsed()>600000)return fail("Native capture exceeded its ten-minute limit.");
        if(frame%(options.fps*5)==0){fprintf(stdout,"Native movie: %d / %d frames\n",frame+1,frames);fflush(stdout);}
    }
    encoder.closeWriteChannel();QElapsedTimer finish;finish.start();
    while(encoder.state()!=QProcess::NotRunning){encoder.waitForFinished(250);drain();if(finish.elapsed()>60000)return fail("Timed out finishing the MP4.");}
    drain();if(encoder.exitStatus()!=QProcess::NormalExit||encoder.exitCode()!=0||QFileInfo(options.movie).size()==0)return fail("The encoder did not produce a complete MP4.");
    fprintf(stdout,"Native movie: %d frames at %d fps; %.6f scene seconds (native loop %.6f).\nMP4: %s\nStill: %s\n",frames,options.fps,duration,period,options.movie.toUtf8().constData(),options.still.toUtf8().constData());return 0;
}

int main(int argc,char **argv){
    QSurfaceFormat format;format.setVersion(3,3);format.setProfile(QSurfaceFormat::CoreProfile);QSurfaceFormat::setDefaultFormat(format);
    QApplication app(argc,argv);const bool movie=app.arguments().size()!=2||app.arguments()[1].startsWith("--");MovieOptions options;
    const QString destination=movie?QString{}:app.arguments()[1];if(movie){if(!movieOptions(app,options))return 2;}else if(!QDir().mkpath(destination))return 2;
    Scene scene;scene.outputSize={1920,1080};scene.add();scene.surfaces[0].corners={{0,0},{1,0},{1,1},{0,1}};
    Canvas output(&scene,false);output.resize(movie?options.size():QSize(640,360));output.show();
    QTimer::singleShot(600,&output,[&]{
        if(!output.graphicsReady){fprintf(stderr,"%s\n",output.graphicsError.toUtf8().constData());app.exit(2);return;}
        if(movie){app.exit(exportMovie(scene,output,options));return;}
        for(int id=0;id<potatoPatterns().size();++id){scene.setPattern(0,id);auto &s=scene.surfaces[0];s.patternPlaying=false;s.patternPhase=id==sleighFlightPattern?12:id==28?30:id==29?10:id==30?18.5:id==31?6:id==32?17:8;scene.touch(true);
            const auto frame=output.grabFramebuffer().scaled(320,180,Qt::IgnoreAspectRatio,Qt::SmoothTransformation);
            if(frame.isNull()||!frame.save(QDir(destination).filePath(QString("pattern-%1.png").arg(id)))){app.exit(2);return;}}
        // Capture small routed characters at projector resolution before cropping.
        // Upscaling their 640px-wide preview made smooth vector art look pixelated.
        output.resize(1920,1080);QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
        const auto blackPath=QDir(destination).filePath("route-background.png");QImage black(2,2,QImage::Format_RGB32);black.fill(Qt::black);black.save(blackPath);scene.setPattern(0,0);scene.assignMedia(0,blackPath);
        for(const auto &entry:devfestEntries)if(entry.routed){auto settings=scene.dynamic;settings.effect=entry.id;settings.members={scene.surfaces[0].routeUid};settings.actorSize=240;settings.playing=false;scene.setDynamic(settings);const auto route=PotatoDynamic::DevFest::makeRoute(settings,scene.dynamicSurfaces);scene.setDynamicTime(route.visits.isEmpty()?1:(route.visits[0].arriveEnd+route.visits[0].holdEnd)*.5);
            const auto raw=output.grabFramebuffer().convertToFormat(QImage::Format_RGB32);QRect lit;for(int y=0;y<raw.height();++y)for(int x=0;x<raw.width();++x){const auto c=raw.pixel(x,y);if(qMax(qRed(c),qMax(qGreen(c),qBlue(c)))>16)lit=lit.united(QRect(x,y,1,1));}
            if(entry.id==3){const int half=qRound(raw.width()*240.0/1920.0*1.1);lit=QRect(raw.width()/2-half,raw.height()/2-half,half*2,half*2);} const auto cropped=lit.isEmpty()?raw:raw.copy(lit.adjusted(-12,-12,12,12).intersected(raw.rect()));QImage image(320,180,QImage::Format_RGB32);image.fill(Qt::black);QPainter painter(&image);const auto fitted=cropped.scaled(300,160,Qt::KeepAspectRatio,Qt::SmoothTransformation);painter.drawImage((320-fitted.width())/2,(180-fitted.height())/2,fitted);painter.end();if(!image.save(QDir(destination).filePath(QString("pattern-%1.png").arg(devfestCatalogKey(entry))))){app.exit(2);return;}}
        QFile::remove(blackPath);fprintf(stdout,"Native thumbnails: %lld plus five routes\n",static_cast<long long>(potatoPatterns().size()));app.exit(0);
    });return app.exec();
}
