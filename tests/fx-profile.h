#pragma once
#include <QApplication>
#include <QElapsedTimer>
#include <QTimer>
#include <functional>
#include <memory>

// Actual repaint intervals, CPU stages, nonblocking GPU queries and UI latency.
// These are renderer measurements, not a physical projector presentation probe.
// All mappings are synthetic. Overlap measures four full-screen shader layers.
template<class Window> void profileFx(Window &window,QApplication &app,const QStringList &args){
    if(args.contains("--profile-static-theme"))app.setProperty("potatoAmbientPaused",true);
    if(auto *chrome=window.template findChild<QObject*>("potatoChromeMaterial"))static_cast<PotatoMaterial::ChromeMaterial*>(chrome)->profilePainting=true;
    window.output->profileRendering=true;window.output->show();const auto scale=window.output->devicePixelRatioF();
    window.output->resize(qRound(1920/scale),qRound(1080/scale));
    // A second editor Canvas avoids startup-hidden/occluded main-window bias.
    // Both real renderers remain visible on one desktop; output stays 1080p.
    const bool realEditor=args.contains("--profile-real-editor");
    PotatoAmbient::Detail::store().profiling=true;
    auto preview=realEditor?std::shared_ptr<Canvas>(window.canvas,[](Canvas*){}):std::make_shared<Canvas>(&window.scene,true);
    preview->profileRendering=true;
    if(!realEditor){preview->setWindowTitle("Potato FX performance check — editor");preview->resize(qRound(960/scale),qRound(540/scale));}
    window.output->move(0,0);
    if(realEditor){window.resize(1280,800);window.move(12,12);window.raise();}
    else{preview->move(12,12);preview->show();preview->raise();if(args.contains("--profile-hide-main"))window.hide();}
    qInfo()<<"FX CONFIG real-editor"<<realEditor<<"swap-interval"<<QSurfaceFormat::defaultFormat().swapInterval();
    struct State {int pattern=5,last=int(potatoPatterns().size())-1,layers=1,dynamic=0,cells=2,density=36;bool warp=false,entrance=false,densityOverride=false;};auto state=std::make_shared<State>();state->warp=args.contains("--profile-warp");state->entrance=args.contains("--profile-entrance");
    const int first=args.indexOf("--first-pattern"),last=args.indexOf("--last-pattern");
    if(first>=0&&first+1<args.size())state->pattern=args[first+1].toInt();
    if(last>=0&&last+1<args.size())state->last=args[last+1].toInt();
    const int effect=args.indexOf("--dynamic-effect");if(effect>=0&&effect+1<args.size()){state->dynamic=args[effect+1].toInt();state->pattern=state->last=0;}
    if(state->entrance)state->pattern=state->last=0;
    const int cells=args.indexOf("--profile-cells"),density=args.indexOf("--profile-density");
    if(cells>=0&&cells+1<args.size())state->cells=args[cells+1].toInt();
    if(density>=0&&density+1<args.size()){state->density=args[density+1].toInt();state->densityOverride=true;}
    if(state->pattern<0||state->last<state->pattern||state->last>=potatoPatterns().size()||state->dynamic<0||state->dynamic>7||state->cells<1||state->cells>16||state->density<8||state->density>80){
        QTimer::singleShot(0,&app,[&app]{qInfo()<<"FX PROFILE FAIL invalid pattern range";app.exit(2);});return;
    }
    auto step=std::make_shared<std::function<void()>>();std::weak_ptr<std::function<void()>> weak=step;
    *step=[&window,&app,state,weak,preview,args]{
        auto keep=weak.lock();if(state->pattern>state->last){app.exit(0);return;}
        auto &scene=window.scene;scene.newProject();
        for(int i=0;i<state->layers;++i){if(i)scene.add();scene.setPattern(i,state->pattern);scene.surfaces[i].corners={QPointF(0,0),QPointF(1,0),QPointF(1,1),QPointF(0,1)};scene.surfaces[i].subdivide(state->cells);
            if(state->warp)for(auto &point:scene.surfaces[i].mesh)point.setY(point.y()+.015*std::sin(point.x()*3.141592653589793)*std::sin(point.y()*3.141592653589793));
            scene.setBlend(i,2);}
        const int timeArgument=args.indexOf("--profile-time");
        if(timeArgument>=0&&timeArgument+1<args.size()){
            bool valid=false;const double time=args[timeArgument+1].toDouble(&valid);
            if(!valid||!std::isfinite(time)){qInfo()<<"FX PROFILE FAIL invalid phase";app.exit(2);return;}
            for(auto &surface:scene.surfaces)surface.patternPhase=time;
        }
        if(state->dynamic){PotatoDynamic::Settings settings;settings.effect=state->dynamic;settings.density=state->density;for(const auto &s:scene.surfaces)settings.members<<(isDevfestRoute(settings.effect)?s.routeUid:s.id);scene.setDynamic(settings);scene.setDynamicTime(30);}
        if(state->densityOverride&&!state->dynamic&&!state->entrance){for(int i=0;i<scene.surfaces.size();++i){auto look=scene.surfaces[i].fx;look.density=state->density;scene.setFxLook(i,look);}}
        if(args.contains("--check-profile-density")&&state->densityOverride&&!state->dynamic&&!state->entrance){
            for(const auto &s:scene.surfaces)if(s.fx.density!=state->density){qInfo()<<"FX PROFILE FAIL requested density"<<state->density<<"actual"<<s.fx.density;app.exit(2);return;}
        }
        scene.select(0);scene.dirty=false;
        if(state->entrance){scene.playEntrance();scene.setEntranceTime(3);}
        auto *pulse=new QTimer(&window);if(state->pattern==0){QObject::connect(pulse,&QTimer::timeout,&window,[&window,preview]{window.output->update();preview->update();});pulse->start(16);}
        QTimer::singleShot(400,&window,[&window,&app,state,keep,preview,pulse]{
            const auto out=window.output->paintedFrames,editor=preview->paintedFrames;
            const auto outStats=window.output->renderStats,editorStats=preview->renderStats;
            auto *chrome=static_cast<PotatoMaterial::ChromeMaterial*>(window.template findChild<QObject*>("potatoChromeMaterial"));
            const auto chromeNs=chrome?chrome->profilePaintNs:0,chromeCalls=chrome?chrome->profilePaintCalls:0;
            const auto &ambient=PotatoAmbient::Detail::store();
            const std::array<quint64,5> ambientBefore={ambient.environmentNs,ambient.samplingNs,ambient.treatmentNs,ambient.frames,ambient.environmentWorkerNs};
            window.output->profileFrameIntervals.clear();preview->profileFrameIntervals.clear();
            auto elapsed=std::make_shared<QElapsedTimer>();elapsed->start();
            auto delays=std::make_shared<QVector<qint64>>();auto heartbeat=std::make_shared<QElapsedTimer>();heartbeat->start();
            auto *response=new QTimer(&window);response->setTimerType(Qt::PreciseTimer);QObject::connect(response,&QTimer::timeout,&window,[delays,heartbeat]{delays->append(std::max<qint64>(0,heartbeat->restart()-8));});response->start(8);
            QTimer::singleShot(2000,&window,[&window,&app,state,keep,preview,pulse,out,editor,elapsed,outStats,editorStats,delays,response,chrome,chromeNs,chromeCalls,ambientBefore]{
                response->stop();response->deleteLater();
                pulse->stop();pulse->deleteLater();
                if(!window.output->graphicsReady||!preview->graphicsReady){qInfo()<<"FX PROFILE FAIL a renderer could not initialize graphics";app.exit(2);return;}
                const auto seconds=elapsed->elapsed()/1000.0;
                qInfo().noquote()<<QString("FX PROFILE %1 layers=%2 output=%3x%4 output-repaints/s=%5 editor-repaints/s=%6")
                    .arg(state->entrance?QString("Potato Scan"):state->dynamic?QString("Dynamic FX %1").arg(state->dynamic):potatoPatterns()[state->pattern]).arg(state->layers)
                    .arg(qRound(window.output->width()*window.output->devicePixelRatioF())).arg(qRound(window.output->height()*window.output->devicePixelRatioF()))
                    .arg((window.output->paintedFrames-out)/seconds,0,'f',1).arg((preview->paintedFrames-editor)/seconds,0,'f',1);
                auto ms=[](quint64 ns,quint64 count){return count?ns/1000000.0/count:0.0;};
                const auto a=window.output->renderStats,b=preview->renderStats;
                qInfo()<<"FX COMPOSE/second"<<(a.compositions-outStats.compositions)/seconds<<(b.compositions-editorStats.compositions)/seconds;
                if(chrome)qInfo()<<"FX CHROME paint-ms/second"<<(chrome->profilePaintNs-chromeNs)/1e6/seconds<<"calls/second"<<(chrome->profilePaintCalls-chromeCalls)/seconds;
                const auto &ambient=PotatoAmbient::Detail::store();
                qInfo()<<"FX AMBIENT ms/second environment/sample/treatment"<<(ambient.environmentNs-ambientBefore[0])/1e6/seconds<<(ambient.samplingNs-ambientBefore[1])/1e6/seconds<<(ambient.treatmentNs-ambientBefore[2])/1e6/seconds<<"environments/second"<<(ambient.frames-ambientBefore[3])/seconds;
                qInfo()<<"FX AMBIENT worker-ms/second"<<(ambient.environmentWorkerNs-ambientBefore[4])/1e6/seconds;
                qInfo()<<"FX STAGES setup-ms"<<ms(a.setupNs-outStats.setupNs,window.output->paintedFrames-out)<<ms(b.setupNs-editorStats.setupNs,preview->paintedFrames-editor)<<"native-ms"<<ms(a.nativeNs-outStats.nativeNs,window.output->paintedFrames-out)<<ms(b.nativeNs-editorStats.nativeNs,preview->paintedFrames-editor);
                auto percentile=[](QVector<double> values,double quantile){if(values.isEmpty())return 0.0;std::sort(values.begin(),values.end());return values[qMin(values.size()-1,qsizetype(values.size()*quantile))];};
                qInfo().noquote()<<QString("FX TIMING paint-ms=%1/%2 composition-ms=%3/%4 interval-p50-ms=%5/%6 interval-p95-ms=%7/%8 renderer=%9")
                    .arg(ms(a.paintNs-outStats.paintNs,window.output->paintedFrames-out),0,'f',2).arg(ms(b.paintNs-editorStats.paintNs,preview->paintedFrames-editor),0,'f',2)
                    .arg(ms(a.composeNs-outStats.composeNs,a.compositions-outStats.compositions),0,'f',2).arg(ms(b.composeNs-editorStats.composeNs,b.compositions-editorStats.compositions),0,'f',2)
                    .arg(percentile(window.output->profileFrameIntervals,.5),0,'f',2).arg(percentile(preview->profileFrameIntervals,.5),0,'f',2)
                    .arg(percentile(window.output->profileFrameIntervals,.95),0,'f',2).arg(percentile(preview->profileFrameIntervals,.95),0,'f',2).arg(window.output->graphicsDescription);
                qInfo().noquote()<<QString("FX COST output-mesh-ms/frame=%1 editor-mesh-ms/frame=%2 output-GPU-ms/pass=%3 editor-GPU-ms/pass=%4 GPU-samples=%5/%6")
                    .arg(ms(a.meshNs-outStats.meshNs,window.output->paintedFrames-out),0,'f',3).arg(ms(b.meshNs-editorStats.meshNs,preview->paintedFrames-editor),0,'f',3)
                    .arg(ms(a.gpuNs-outStats.gpuNs,a.gpuSamples-outStats.gpuSamples),0,'f',3).arg(ms(b.gpuNs-editorStats.gpuNs,b.gpuSamples-editorStats.gpuSamples),0,'f',3)
                    .arg(a.gpuSamples-outStats.gpuSamples).arg(b.gpuSamples-editorStats.gpuSamples);
                std::sort(delays->begin(),delays->end());const auto p95=delays->isEmpty()?0:delays->at(qMin(delays->size()-1,delays->size()*95/100));
                const int actualDensity=state->dynamic?window.scene.dynamic.density:window.scene.surfaces.first().fx.density;
                qInfo()<<"FX RESPONSIVENESS heartbeat-p95-late-ms"<<p95<<"max-late-ms"<<(delays->isEmpty()?0:delays->last())<<"cells"<<state->cells<<"density"<<actualDensity<<"warped"<<state->warp;
                if(window.output->paintedFrames==out||preview->paintedFrames==editor){qInfo()<<"FX PROFILE FAIL a renderer was not repainting";app.exit(2);return;}
                if(state->layers==1)state->layers=4;else{state->layers=1;++state->pattern;}
                (*keep)();
            });
        });
    };QTimer::singleShot(650,&window,[step]{(*step)();});
}
