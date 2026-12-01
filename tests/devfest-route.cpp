#include "dynamic.h"
#include "devfest-route.h"
#include <QCoreApplication>
#include <QJsonArray>
#include <QSet>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

using namespace PotatoDynamic;
static void check(bool value,const char *label) {
    if(!value)throw std::runtime_error(label);
    std::cout<<"PASS "<<label<<'\n';
}
static Surface panel(QString id,QRectF bounds,int instance) {
    Surface s;s.id=id;s.boundary={bounds.topLeft(),bounds.topRight(),bounds.bottomRight(),bounds.bottomLeft()};s.instanceIndex=instance;
    QTransform::quadToQuad({{0,0},{1,0},{1,1},{0,1}},s.boundary,s.projection);return s;
}
static bool same(const Frame &a,const Frame &b) {
    if(a.stage!=b.stage||a.shapes.size()!=b.shapes.size()||a.titleOpacity!=b.titleOpacity)return false;
    for(int i=0;i<a.shapes.size();++i){const auto &x=a.shapes[i],&y=b.shapes[i];
        if(x.surfaceId!=y.surfaceId||x.points!=y.points||x.color!=y.color||x.filled!=y.filled||x.width!=y.width||x.outputWidth!=y.outputWidth||x.surfaceInstance!=y.surfaceInstance)return false;}
    return true;
}
static bool bounded(const Frame &f,const QVector<Surface> &panels) {
    if(f.shapes.size()>500||f.titleOpacity!=0)return false;
    for(const auto &shape:f.shapes){
        bool found=false;for(const auto &panel:panels)found|=shape.surfaceId==panel.id&&shape.surfaceInstance==panel.instanceIndex;
        if(!found||shape.points.size()<3||shape.points.size()>32||!shape.filled||shape.width!=0||shape.outputWidth!=0||!shape.color.isValid())return false;
        for(const auto &point:shape.points)if(!std::isfinite(point.x())||!std::isfinite(point.y())||point.x()<0||point.y()<0||point.x()>1||point.y()>1)return false;
    }
    return true;
}
static QRectF physicalBounds(const Frame &frame,const QVector<Surface> &panels) {
    bool first=true;QRectF result;
    for(const auto &shape:frame.shapes)for(const auto &panel:panels)if(panel.instanceIndex==shape.surfaceInstance){
        for(const auto &uv:shape.points){const auto p=mappedPoint(panel,uv);if(first){result=QRectF(p,p);first=false;}else{result.setLeft(std::min(result.left(),p.x()));result.setRight(std::max(result.right(),p.x()));result.setTop(std::min(result.top(),p.y()));result.setBottom(std::max(result.bottom(),p.y()));}}
        break;
    }
    return result;
}
static double areaOn(const Frame &frame,int instance) {
    double result=0;for(const auto &shape:frame.shapes)if(shape.surfaceInstance==instance){double area=0;for(int i=0;i<shape.points.size();++i)area+=DevFest::cross(shape.points[i],shape.points[(i+1)%shape.points.size()]);result+=std::abs(area);}
    return result;
}
static double holdTime(const DevFest::Visit &visit,double progress=.5) {return visit.arriveEnd+(visit.holdEnd-visit.arriveEnd)*progress;}
int main(int argc,char **argv) {
    QCoreApplication app(argc,argv);
    try {
        const QVector<Surface> panels{panel("route-z",{0,0,500,500},8),panel("route-a",{700,120,400,400},3),panel("route-m",{1450,-100,450,450},12)};
        for(int effect=3;effect<=7;++effect) {
            auto settings=Settings::fromJson({{"effect",effect}});
            check(settings.effect==effect,"DevFest effect identity survives project decoding");
            check(!frame(settings,panels,2).shapes.isEmpty(),"each routed DevFest scene produces visible artwork");
            settings.routeReverse=true;settings.actorSize=172;settings.brightness=63;settings.gapSpeed=145;settings.members={"route-z","route-m","route-a"};
            check(Settings::fromJson(settings.json())==settings,"routed controls and saved member order round trip");
            settings.routeReverse=false;settings.actorSize=100;settings.brightness=100;
            const auto route=DevFest::makeRoute(settings,panels);
            bool geometry=true,visited=true;
            for(int i=0;i<181;++i)geometry&=bounded(frame(settings,panels,route.period*i/181.0),panels);
            for(const auto &visit:route.visits){const auto f=frame(settings,panels,holdTime(visit));visited&=areaOn(f,panels[route.stops[visit.stop].surface].instanceIndex)>0;}
            check(geometry&&visited,"whole loop stays bounded and visibly visits every ordered member");
            const auto first=frame(settings,panels,0),repeat=frame(settings,panels,route.period);
            check(same(first,repeat)&&same(frame(settings,panels,2.312),frame(settings,panels,2.312)),"absolute time reproduces deterministic geometry and exact loop boundary");
            double boundaryAlpha=0;for(const auto &f:{frame(settings,panels,.0001),frame(settings,panels,route.period-.0001)})for(const auto &shape:f.shapes)boundaryAlpha=std::max(boundaryAlpha,double(shape.color.alphaF()));
            check(boundaryAlpha<.002,"opening and closing reset beat has no visible loop pop");
            const QVector<Surface> single{panels[0]};const auto singleRoute=DevFest::makeRoute(settings,single);
            check(!frame(settings,single,holdTime(singleRoute.visits[0])).shapes.isEmpty()&&bounded(frame(settings,single,singleRoute.period*.8),single),"each scene has a usable single-panel performance");
            auto dark=settings;dark.brightness=0;check(frame(dark,panels,2).shapes.isEmpty(),"zero brightness leaves a transparent overlay");
            check(same(frame(settings,panels,std::numeric_limits<double>::infinity()),first),"non-finite clock is sanitized to the reset frame");
        }
        const auto clamped=Settings::fromJson({{"effect",7},{"actorSize",1000},{"brightness",-1},{"gapSpeed",0},{"routeReverse",true},{"members",QJsonArray{"z","z","a","",2}}});
        check(clamped.actorSize==240&&clamped.brightness==0&&clamped.gapSpeed==25&&clamped.routeReverse&&clamped.members==QStringList{"z","a"},"malformed routed controls are bounded without sorting membership");
        const auto lower=Settings::fromJson({{"actorSize",0},{"brightness",200},{"gapSpeed",400}});
        check(lower.actorSize==32&&lower.brightness==100&&lower.gapSpeed==300,"opposite control limits are clamped");
        Settings legacy;legacy.effect=1;
        const QJsonObject legacyJson{{"effect",1},{"speed",100},{"density",36},{"palette",0},{"glitch",35},{"snakeWidth",40},{"cellSize",56},{"playing",true},{"seed",double(0x504f5441u)},{"members",QJsonArray{}}};
        check(legacy.json()==legacyJson,"legacy Dynamic settings retain their exact pre-event JSON contract");
        Settings courier;courier.effect=3;
        const auto route=DevFest::makeRoute(courier,panels);const auto first=frame(courier,panels,holdTime(route.visits[0],.35));
        check(route.stops[0].surface==0&&areaOn(first,8)>areaOn(first,3),"input route starts on z rather than alphabetically sorting to a");
        auto reversed=courier;reversed.routeReverse=true;const auto reverseRoute=DevFest::makeRoute(reversed,panels);
        const auto reverseFrame=frame(reversed,panels,holdTime(reverseRoute.visits[0],.35));
        check(reverseRoute.stops[0].surface==2&&areaOn(reverseFrame,12)>areaOn(reverseFrame,3),"reverse starts the same performance on the last member");
        const QVector<Surface> gapPanels{panel("left",{0,0,400,400},1),panel("right",{1000,0,400,400},2)};
        const auto gapRoute=DevFest::makeRoute(courier,gapPanels);const auto &leg=gapRoute.visits[0];
        const auto gap=DevFest::sample(gapRoute,leg.depart+1);
        check(std::abs(leg.end-leg.depart-2)<1e-8&&gap.phase==DevFest::Phase::Gap&&std::abs(gap.point.x()-700)<1e-8&&std::abs(gap.point.y()-200)<1e-8,"600-pixel physical gap consumes two seconds and has a real intermediate position");
        auto faster=courier;faster.gapSpeed=200;const auto fasterRoute=DevFest::makeRoute(faster,gapPanels);
        check(std::abs(fasterRoute.visits[0].end-fasterRoute.visits[0].depart-1)<1e-8&&fasterRoute.visits[0].depart==leg.depart,"gap-speed changes gap duration while preserving on-panel choreography");
        const QVector<Surface> touching{gapPanels[0],panel("right",{400,0,400,400},2)};
        const auto touchRoute=DevFest::makeRoute(courier,touching);
        check(std::abs(touchRoute.visits[0].end-touchRoute.visits[0].depart)<1e-8,"touching edges do not insert a false black-gap wait");
        bool gapClipped=true;for(const auto &shape:frame(courier,gapPanels,leg.depart+1).shapes){const auto &surface=gapPanels[shape.surfaceInstance-1];for(const auto &uv:shape.points){const double x=mappedPoint(surface,uv).x();gapClipped&=x<=400.000001||x>=999.999999;}}
        check(gapClipped,"projected primitive vertices never illuminate the unmapped gap");
        Settings gecko;gecko.effect=7;
        auto regular=panel("shape",{0,0,500,500},4),large=panel("shape",{0,0,1000,1000},4);
        auto warped=regular;warped.cells=2;warped.mesh={{0,0},{.5,-.12},{1,0},{-.09,.5},{.69,.31},{1.08,.5},{0,1},{.48,1.08},{1,1}};
        // At 8s all three fixtures are holding. Use the same clock, not the
        // midpoint of differently timed routes: tail/foot poses depend on time.
        auto bounds=[&](Surface surface){return physicalBounds(frame(gecko,{surface},8),{surface});};
        const auto regularBounds=bounds(regular),largeBounds=bounds(large),warpedBounds=bounds(warped);
        check(regularBounds.width()>80&&std::abs(regularBounds.width()-largeBounds.width())<.001&&std::abs(regularBounds.height()-largeBounds.height())<.001,"character retains physical dimensions across twofold panel sizes");
        check(std::abs(regularBounds.width()-warpedBounds.width())<.001&&std::abs(regularBounds.height()-warpedBounds.height())<.001,"per-triangle inverse mapping preserves artwork across a strongly warped interior vertex");
        auto small=gecko;small.actorSize=50;
        const auto smallBounds=physicalBounds(frame(small,{regular},8),{regular});
        check(std::abs(smallBounds.width()*2-regularBounds.width())<.001,"effect size changes output-pixel dimensions predictably");
        auto duplicate=regular;duplicate.boundary.translate(700,0);QTransform::quadToQuad({{0,0},{1,0},{1,1},{0,1}},duplicate.boundary,duplicate.projection);duplicate.instanceIndex=9;
        Settings relay;relay.effect=4;QSet<int> addressed;for(const auto &shape:frame(relay,{regular,duplicate},2).shapes)addressed.insert(shape.surfaceInstance);
        check(addressed==QSet<int>{4,9},"primitive instance addresses distinguish duplicate old surface identifiers");
        const auto relayRoute=DevFest::makeRoute(relay,panels);
        check(relayRoute.visits.size()==5&&relayRoute.visits[3].stop==1&&relayRoute.visits[3].returning&&relayRoute.visits[4].stop==0,"relay acknowledgement folds flags in reverse order");
        QVector<Surface> many;for(int i=0;i<150;++i)many<<panel(QString::number(i),{double(i%15)*90,double(i/15)*90,70,70},i);
        bool boundedLarge=true;for(int effect=3;effect<=7;++effect){Settings s;s.effect=effect;s.actorSize=240;boundedLarge&=bounded(frame(s,many,12.5),many);}
        check(boundedLarge,"exceptional routes retain the 500-primitive geometry budget");
        check(frame(courier,{},3).shapes.isEmpty(),"empty route produces no artwork");
    }catch(const std::exception &error){std::cerr<<"FAIL "<<error.what()<<'\n';return 1;}
    return 0;
}
