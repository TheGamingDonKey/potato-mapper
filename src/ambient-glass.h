#pragma once
#include "liquid-glass.h"
#include <QCache>
#include <QElapsedTimer>
#include <QThreadPool>
#include <array>
#include <atomic>
#include <memory>

// The approved Ambient Glass study, rendered entirely from original light
// fields. One bounded environment is shared by chrome, dialogs and menus;
// neither the desktop nor the scene/projector framebuffer is sampled.
namespace PotatoAmbient {
using Role=PotatoGlass::Role;
inline bool active(){return qApp&&qApp->property("potatoInterfaceTheme").toString()==QStringLiteral("ambientglass1");}
inline bool clearGlass(){return qApp&&qApp->property("potatoAmbientGlass").toString()==QStringLiteral("clear");}
inline QColor accent(){return QColor("#A9D2CA");}
inline bool opaque(){return PotatoGlass::reducedTransparency()||PotatoGlass::increasedContrast();}
inline qreal speed(){
    bool ok=false;const qreal value=qApp?qApp->property("potatoAmbientSpeed").toDouble(&ok):.5;
    return ok&&std::isfinite(value)?qBound(.2,value,2.4):.5;
}
inline qreal intensity(){
    bool ok=false;const qreal value=qApp?qApp->property("potatoAmbientIntensity").toDouble(&ok):.65;
    return ok&&std::isfinite(value)?qBound(.2,value,1.0):.65;
}
inline qreal radius(Role role){
    if(role==Role::Foundation||role==Role::Shell)return 0;
    if(role==Role::Panel||role==Role::Dialog)return 8;
    if(role==Role::Well)return 6;
    return 5;
}

namespace Detail {
constexpr qreal tau=6.28318530717958647692;
struct EnvironmentInput {
    QSizeF scene;
    QSize pixels;
    std::array<QImage,4> lights;
    QImage caustic;
    qreal seconds=0,intensity=0;
};
struct EnvironmentJob {
    EnvironmentInput input;
    QImage image;
    quint64 epoch=0,renderNs=0;
    bool profiling=false;
    std::atomic<bool> ready{false};
};
struct Store {
    QImage environment;
    std::array<QImage,4> lights;
    QImage caustic;
    QSizeF scene;
    qreal seconds=0,intensity=-1;
    quint64 frames=0;
    bool dirty=true;
    bool asynchronous=false;
    quint64 epoch=0;
    // Keep this sentinel even when invalidated. A theme/size change cannot
    // queue another render until the one outstanding job has completed.
    std::shared_ptr<EnvironmentJob> job;
    // Static translucent decoration only. The shared animated field remains
    // live; evict old sizes/states rather than accumulating resized controls.
    QCache<QString,QImage> treatments{8192}; // KiB: at most 8 MiB.
    bool profiling=false;
    quint64 environmentNs=0,environmentWorkerNs=0,samplingNs=0,treatmentNs=0;
};
inline Store &store(){static Store value;return value;}
struct ProfileCost {
    quint64 &total;QElapsedTimer clock;
    explicit ProfileCost(quint64 &value):total(value){if(store().profiling)clock.start();}
    ~ProfileCost(){if(clock.isValid())total+=clock.nsecsElapsed();}
};
inline void publish(){
    if(!qApp)return;const auto &s=store();
    qApp->setProperty("potatoAmbientSeconds",s.seconds);
    qApp->setProperty("potatoAmbientFrames",QVariant::fromValue<qulonglong>(s.frames));
    qApp->setProperty("potatoAmbientEnvironmentPixels",QVariant::fromValue<qlonglong>(qint64(s.environment.width())*s.environment.height()));
}
inline QImage glow(const QColor &colour,bool caustic=false){
    QImage image(256,256,QImage::Format_ARGB32_Premultiplied);image.fill(Qt::transparent);
    QRadialGradient gradient(128,128,128);
    const auto stop=[&](qreal position,qreal opacity){QColor color=colour;color.setAlphaF(opacity);gradient.setColorAt(position,color);};
    if(caustic){stop(0,0);stop(.52,0);stop(.64,.045);stop(.72,.17);stop(.79,.055);stop(.92,0);stop(1,0);}
    else{stop(0,.88);stop(.24,.68);stop(.52,.31);stop(.78,.075);stop(1,0);}
    QPainter p(&image);p.fillRect(image.rect(),gradient);return image;
}
inline void ensureTextures(){
    auto &s=store();if(!s.caustic.isNull())return;
    const std::array<QColor,4> colors={QColor(63,184,165),QColor(210,128,88),QColor(148,106,191),QColor(92,143,186)};
    for(size_t i=0;i<colors.size();++i)s.lights[i]=glow(colors[i]);
    s.caustic=glow(QColor(168,211,215),true);
}
inline QSizeF environmentScene(const QSizeF &requested){
    return QSizeF(qMax(1.0,requested.width()),qMax(1.0,requested.height()));
}
inline EnvironmentInput environmentInput(const QSizeF &scene,qreal light){
    const auto &s=store();
    const qreal scale=qMin(1.0,qMin(800.0/scene.width(),500.0/scene.height()));
    const QSize pixels(qMax(1,qFloor(scene.width()*scale)),qMax(1,qFloor(scene.height()*scale)));
    return {scene,pixels,s.lights,s.caustic,s.seconds,light};
}
// Pure image rendering: worker threads see only immutable, implicitly shared
// texture snapshots and their own destination. No QWidget, qApp or Store access.
inline QImage renderEnvironment(const EnvironmentInput &input){
    QImage image(input.pixels,QImage::Format_RGB32);
    if(image.isNull())return image;
    QPainter p(&image);p.setRenderHint(QPainter::SmoothPixmapTransform);
    p.fillRect(image.rect(),QColor("#080D17"));
    p.scale(input.pixels.width(),input.pixels.height());p.setCompositionMode(QPainter::CompositionMode_Screen);
    const auto field=[&](const QImage &texture,qreal x,qreal y,qreal w,qreal h,qreal angle,qreal opacity){
        p.save();p.translate(x,y);p.rotate(qRadiansToDegrees(angle));p.setOpacity(opacity*input.intensity);
        p.drawImage(QRectF(-w*.5,-h*.5,w,h),texture);p.restore();
    };
    const qreal t=input.seconds;
    // Exact normalized paths, colours and constant amplitudes from backdrop.js.
    field(input.lights[0],.13+.16*std::sin(tau*t/61+.2),.35+.21*std::cos(tau*t/73+.5),1.04,1.14,.18*std::sin(tau*t/53),.92);
    field(input.lights[1],.61+.19*std::sin(tau*t/71+1.8),.07+.13*std::sin(tau*t/47+.9),.98,.66,-.35+.2*std::cos(tau*t/67),.76);
    field(input.lights[2],.75+.15*std::cos(tau*t/59+.7),.60+.22*std::sin(tau*t/43+1.4),1.12,1.22,.24*std::sin(tau*t/69+1.2),.64);
    field(input.lights[3],.34+.22*std::sin(tau*t/67+2.7),.79+.14*std::cos(tau*t/53+2.2),1.18,.86,-.3+.17*std::sin(tau*t/41),.49);
    field(input.caustic,.24+.24*std::sin(tau*t/75+.8),.18+.18*std::cos(tau*t/57+1.7),1.32,.91,-.38+.16*std::sin(tau*t/63),.42);
    field(input.caustic,.83+.15*std::sin(tau*t/63+2.4),.71+.19*std::cos(tau*t/71+.4),1.02,1.38,.28+.13*std::sin(tau*t/49),.28);
    p.end();return image;
}
inline void ensureEnvironment(const QSizeF &requested){
    auto &s=store();const QSizeF scene=environmentScene(requested);
    const qreal light=PotatoAmbient::intensity();
    const bool compatible=s.scene==scene&&s.intensity==light&&!s.environment.isNull();
    // Only the GUI motion tick may publish a completed job. Ordinary paints,
    // including hover/capture after Pause, keep the last complete frame.
    if(compatible&&(!s.dirty||s.asynchronous))return;
    ProfileCost cost(s.environmentNs);
    ensureTextures();
    QImage image=renderEnvironment(environmentInput(scene,light));
    if(image.isNull())return;
    ++s.epoch; // A pending result must not overwrite this resize/light fallback.
    s.environment=std::move(image);s.scene=scene;s.intensity=light;s.dirty=false;
    ++s.frames;publish();
}
inline void sampleEnvironment(QPainter &p,const QRectF &rect,const QPointF &origin,const QSizeF &scene){
    ensureEnvironment(scene);const auto &image=store().environment;
    ProfileCost cost(store().samplingNs);
    // A dialog can extend beyond the editor. Extend its edge pixels rather than
    // introducing blank strips, without allocating a cropped image per control.
    const qreal sx=image.width()/qMax(1.0,scene.width()),sy=image.height()/qMax(1.0,scene.height());
    const QRectF source(origin.x()*sx,origin.y()*sy,rect.width()*sx,rect.height()*sy);
    const qreal x[4]={rect.left(),rect.left()+qBound(0.0,-source.left()/sx,rect.width()),
        rect.left()+qBound(0.0,(image.width()-source.left())/sx,rect.width()),rect.right()};
    const qreal y[4]={rect.top(),rect.top()+qBound(0.0,-source.top()/sy,rect.height()),
        rect.top()+qBound(0.0,(image.height()-source.top())/sy,rect.height()),rect.bottom()};
    for(int row=0;row<3;++row)for(int col=0;col<3;++col){
        const QRectF target(QPointF(x[col],y[row]),QPointF(x[col+1],y[row+1]));
        if(target.width()<=0||target.height()<=0)continue;
        const qreal left=col==0?0:col==2?image.width()-1:qBound(0.0,source.left()+(target.left()-rect.left())*sx,qreal(image.width()-1));
        const qreal top=row==0?0:row==2?image.height()-1:qBound(0.0,source.top()+(target.top()-rect.top())*sy,qreal(image.height()-1));
        p.drawImage(target,image,QRectF(left,top,col==1?target.width()*sx:1,row==1?target.height()*sy:1));
    }
}

inline void drawTreatment(QPainter &p,const QRectF &rect,Role role,int state,bool solid,bool clear,bool contrast){
    const bool disabled=state&8,pressed=(state&2)&&!disabled;
    const bool primary=(state&32)&&role==Role::Button;
    const qreal r=qMin(PotatoAmbient::radius(role),qMin(rect.width(),rect.height())*.5);
    QPainterPath shape;shape.addRoundedRect(rect,r,r);
    p.save();p.setRenderHint(QPainter::Antialiasing);p.setRenderHint(QPainter::SmoothPixmapTransform);p.setClipPath(shape,Qt::IntersectClip);
    if(role!=Role::Foundation){
        // Main material tint is the preview's Clear .30/.22 or Smoked .53/.46.
        QLinearGradient tint(rect.topLeft(),rect.bottomRight());
        tint.setColorAt(0,clear?QColor(7,15,21,77):QColor(7,11,17,135));
        tint.setColorAt(1,clear?QColor(6,13,20,56):QColor(6,10,16,117));
        if(!solid)p.fillRect(rect,tint);
        if(role==Role::Input||role==Role::Well)p.fillRect(rect,QColor(3,9,15,role==Role::Input?65:34));
        else if(role==Role::Button||role==Role::Heading){
            const int strength=disabled?6:(pressed?10:((state&1)?30:15));
            p.fillRect(rect,QColor(205,229,238,strength));
        }
        if((state&4)&&!primary)p.fillRect(rect,QColor(142,185,207,32));
        if(primary){
            QLinearGradient button(rect.topLeft(),rect.bottomRight());
            button.setColorAt(0,QColor(64,110,173,disabled?80:230));button.setColorAt(1,QColor(43,77,135,disabled?80:235));
            p.fillRect(rect,button);
        }
        if(pressed)p.fillRect(rect,QColor(0,0,0,20));
        if(!solid&&!disabled){
            QLinearGradient gloss(rect.topLeft(),rect.bottomRight());
            gloss.setColorAt(0,QColor(209,230,239,8));gloss.setColorAt(.43,Qt::transparent);gloss.setColorAt(1,QColor(165,184,198,2));
            p.fillRect(rect,gloss);
        }
    }
    p.restore();
    if(role==Role::Foundation||role==Role::Section)return;
    p.save();p.setRenderHint(QPainter::Antialiasing);p.setBrush(Qt::NoBrush);
    const QRectF edge=rect.adjusted(.5,.5,-.5,-.5);
    const bool control=role==Role::Button||role==Role::Heading||role==Role::Input;
    const int strength=contrast?150:(disabled?18:((state&1)?82:(control?38:(clear?64:46))));
    QLinearGradient rim(edge.topLeft(),edge.bottomRight());rim.setColorAt(0,QColor(220,240,248,strength));rim.setColorAt(1,QColor(190,219,232,qRound(strength*.5)));
    p.setPen(QPen(QBrush(rim),1));
    if(role==Role::Shell)p.drawLine(edge.bottomLeft(),edge.bottomRight());else p.drawRoundedRect(edge,r,r);
    if(!solid&&!disabled){p.setPen(QColor(243,251,255,14));p.drawLine(QPointF(edge.left()+r,edge.top()+1),QPointF(edge.right()-r,edge.top()+1));}
    p.restore();
}

inline const QImage *treatment(const QSizeF &size,qreal dpr,Role role,int state,bool solid,bool clear,bool contrast){
    auto &cache=store().treatments;
    ProfileCost profile(store().treatmentNs);
    const QSize pixels(qMax(1,qCeil(size.width()*dpr)),qMax(1,qCeil(size.height()*dpr)));
    const qint64 cost=(qint64(pixels.width())*pixels.height()*4+1023)/1024;
    // An unusually large plate uses the original vector path. Do not allocate
    // an image larger than the entire cache or lower its rendering resolution.
    if(cost>cache.maxCost())return nullptr;
    const QString key=QString::number(size.width(),'g',17)+QLatin1Char('x')+QString::number(size.height(),'g',17)
        +QLatin1Char('/')+QString::number(dpr,'g',17)+QLatin1Char('/')+QString::number(int(role))
        +QLatin1Char('/')+QString::number(state)+QLatin1Char('/')+QString::number(int(solid))
        +QString::number(int(clear))+QString::number(int(contrast));
    if(auto *found=cache.object(key))return found;
    auto image=std::make_unique<QImage>(pixels,QImage::Format_ARGB32_Premultiplied);
    image->setDevicePixelRatio(dpr);image->fill(Qt::transparent);
    {QPainter painter(image.get());drawTreatment(painter,QRectF(QPointF(),size),role,state,solid,clear,contrast);}
    auto *result=image.release();
    return cache.insert(key,result,int(cost))?result:nullptr;
}
}

inline void clearCaches(){
    auto &s=Detail::store();++s.epoch;s.asynchronous=false;
    s.environment=QImage();s.scene=QSizeF();s.intensity=-1;s.dirty=true;s.treatments.clear();
    for(auto &light:s.lights)light=QImage();s.caustic=QImage();Detail::publish();
}
inline void advance(double seconds){
    if(!std::isfinite(seconds)||seconds<=0)return;
    auto &s=Detail::store();s.seconds+=seconds;s.dirty=true;
    if(qApp)qApp->setProperty("potatoAmbientSeconds",s.seconds);
}
// Called on the GUI thread after advance(), once per running theme tick. There
// is no completion callback: Pause/hidden windows cannot publish a late frame.
inline void prepareAsync(const QSizeF &requested){
    if(!active()||opaque()||qApp->property("potatoAmbientPaused").toBool()||PotatoGlass::reducedMotion())return;
    auto &s=Detail::store();const QSizeF scene=Detail::environmentScene(requested);
    const qreal light=PotatoAmbient::intensity();s.asynchronous=true;
    if(s.job&&s.job->ready.load(std::memory_order_acquire)){
        auto completed=std::move(s.job);
        if(s.profiling)s.environmentWorkerNs+=completed->renderNs;
        if(completed->epoch==s.epoch&&completed->input.scene==scene&&completed->input.intensity==light&&!completed->image.isNull()){
            s.environment=std::move(completed->image);s.scene=scene;s.intensity=light;
            s.dirty=completed->input.seconds!=s.seconds;++s.frames;Detail::publish();
        }
    }
    // First paint, resize and light changes need an immediately usable image.
    // This also invalidates an older job without dropping its in-flight guard.
    if(s.environment.isNull()||s.scene!=scene||s.intensity!=light)Detail::ensureEnvironment(scene);
    if(s.job||!s.dirty)return;
    Detail::ensureTextures();
    auto job=std::make_shared<Detail::EnvironmentJob>();
    job->input=Detail::environmentInput(scene,light);job->epoch=s.epoch;job->profiling=s.profiling;
    s.job=job;
    QThreadPool::globalInstance()->start([job]{
        QElapsedTimer clock;if(job->profiling)clock.start();
        job->image=Detail::renderEnvironment(job->input);
        if(clock.isValid())job->renderNs=clock.nsecsElapsed();
        job->ready.store(true,std::memory_order_release);
    });
}
inline void paintSurface(QPainter &p,const QRectF &rect,Role role,const QPointF &origin,const QSizeF &scene,int state,const QString &family=QString()){
    Q_UNUSED(family);
    if(rect.width()<1||rect.height()<1)return;
    const bool solid=opaque(),clear=clearGlass(),contrast=PotatoGlass::increasedContrast();
    const qreal r=qMin(PotatoAmbient::radius(role),qMin(rect.width(),rect.height())*.5);
    QPainterPath shape;shape.addRoundedRect(rect,r,r);
    p.save();p.setRenderHint(QPainter::Antialiasing);p.setRenderHint(QPainter::SmoothPixmapTransform);p.setClipPath(shape,Qt::IntersectClip);
    p.fillRect(rect,QColor("#080D17"));
    if(!solid)Detail::sampleEnvironment(p,rect,origin,scene);
    else p.fillRect(rect,contrast?QColor("#101B26"):QColor("#18252D"));
    p.restore();
    if(role==Role::Foundation)return;
    // A translated native widget can reuse a device-pixel plate. Preserve the
    // original vector rendering for unusual scaled/rotated painter callers.
    const auto *plate=p.worldTransform().type()<=QTransform::TxTranslate
        ?Detail::treatment(rect.size(),p.device()->devicePixelRatioF(),role,state,solid,clear,contrast):nullptr;
    if(plate)p.drawImage(rect.topLeft(),*plate);
    else Detail::drawTreatment(p,rect,role,state,solid,clear,contrast);
}
}
