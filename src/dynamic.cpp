#include "dynamic.h"
#include "dynamic-geometry.h"
#include "dynamic-metric.h"
#include "devfest-route.h"
#include <QJsonArray>
#include <QSet>
#include <QTransform>
#include <algorithm>
#include <cmath>
#include <limits>

namespace PotatoDynamic {
bool Settings::operator==(const Settings &o) const {
    return effect==o.effect && speed==o.speed && density==o.density && palette==o.palette
        && glitch==o.glitch && snakeWidth==o.snakeWidth && cellSize==o.cellSize
        && routeReverse==o.routeReverse && actorSize==o.actorSize && brightness==o.brightness && gapSpeed==o.gapSpeed
        && playing==o.playing && seed==o.seed && members==o.members;
}
QJsonObject Settings::json() const {
    QJsonArray ids; for(const auto &id:members) ids.append(id);
    QJsonObject result{{"effect",effect},{"speed",speed},{"density",density},{"palette",palette},
            {"glitch",glitch},{"snakeWidth",snakeWidth},{"cellSize",cellSize},
            {"playing",playing},{"seed",double(seed)},{"members",ids}};
    // Existing project/recovery bytes must not acquire dormant event fields.
    if(effect>=3&&effect<=7){result.insert("routeReverse",routeReverse);result.insert("actorSize",actorSize);result.insert("brightness",brightness);result.insert("gapSpeed",gapSpeed);}
    return result;
}
Settings Settings::fromJson(const QJsonObject &o) {
    Settings s;
    s.effect=o.value("effect").toInt(0); if(s.effect<0 || s.effect>7) s.effect=0;
    s.speed=std::clamp(o.value("speed").toInt(100),10,300);
    s.density=std::clamp(o.value("density").toInt(36),8,80);
    s.palette=std::clamp(o.value("palette").toInt(0),0,5);
    s.glitch=std::clamp(o.value("glitch").toInt(35),0,100);
    s.snakeWidth=std::clamp(o.value("snakeWidth").toInt(40),8,96);
    s.cellSize=std::clamp(o.value("cellSize").toInt(56),24,160);
    s.routeReverse=o.value("routeReverse").toBool(false);
    s.actorSize=std::clamp(o.value("actorSize").toInt(100),32,240);
    s.brightness=std::clamp(o.value("brightness").toInt(100),0,100);
    s.gapSpeed=std::clamp(o.value("gapSpeed").toInt(100),25,300);
    s.playing=o.value("playing").toBool(true);
    const auto value=o.value("seed");
    const double seedNumber=value.toDouble(double(s.seed));
    if(std::isfinite(seedNumber) && seedNumber>=0 && seedNumber<=double(std::numeric_limits<quint32>::max())) s.seed=quint32(seedNumber);
    QSet<QString> seen;
    for(const auto &v:o.value("members").toArray()) {
        if(!v.isString()) continue;
        const auto id=v.toString();
        if(id.isEmpty() || seen.contains(id)) continue;
        seen.insert(id); s.members.append(id);
    }
    return s;
}
Timeline timeline(const Settings &s, int count) {
    if(s.effect!=1 || count<=0) return {};
    const double explore=std::clamp(8.0+3.0*std::min(count,4),11.0,20.0);
    return {explore,explore+3.5,explore+6.5};
}
double ambientStart(const Settings &s, int count) {return timeline(s,count).titleEnd;}

namespace {
constexpr double pi=3.14159265358979323846;
constexpr int maxShapes=500;
constexpr int boundarySamples=32;
double unit(double v) {return std::clamp(v,0.0,1.0);}
double smooth(double v) {v=unit(v);return v*v*(3-2*v);}
double fract(double v) {return v-std::floor(v);}
double lengthSquared(const QPointF &v) {return v.x()*v.x()+v.y()*v.y();}
double dot(const QPointF &a,const QPointF &b) {return a.x()*b.x()+a.y()*b.y();}
QPointF normalized(const QPointF &v) {const double n=std::sqrt(lengthSquared(v));return n>1e-12?v/n:QPointF();}
QPointF mix(const QPointF &a,const QPointF &b,double v) {return a+(b-a)*v;}
QPointF clipped(QPointF p) {return {unit(p.x()),unit(p.y())};}
quint32 scramble(quint32 v) {
    v^=v>>16;v*=0x7feb352du;v^=v>>15;v*=0x846ca68bu;v^=v>>16;return v;
}
quint32 idSeed(const QString &id,quint32 seed) {
    for(const auto c:id) seed=scramble(seed^quint32(c.unicode()));
    return seed;
}
double random(quint32 seed,int index) {return double(scramble(seed+quint32(index)*0x9e3779b9u))/4294967296.0;}
QColor ink(int palette,int index,double alpha) {
    static const QColor colors[6][3]={
        {QColor(65,237,255),QColor(155,100,255),QColor(255,191,94)},
        {QColor(235,235,235),QColor(215,215,215),QColor(255,255,255)},
        {QColor(65,237,255),QColor(44,190,225),QColor(169,248,255)},
        {QColor(160,108,255),QColor(125,78,225),QColor(216,175,255)},
        {QColor(255,188,86),QColor(255,133,59),QColor(255,224,151)},
        {QColor(112,255,196),QColor(60,226,183),QColor(182,255,215)}};
    QColor c=colors[std::clamp(palette,0,5)][((index%3)+3)%3];c.setAlphaF(unit(alpha));return c;
}
struct Builder {
    Frame &out;
    void add(const Surface &s,QPolygonF points,QColor color,bool filled=false,double width=.002,bool closed=true,double outputWidth=0) {
        if(out.shapes.size()>=maxShapes || points.size()<2 || color.alpha()==0) return;
        for(auto &p:points) {
            if(!std::isfinite(p.x()) || !std::isfinite(p.y())) return;
            if(outputWidth<=0)p=clipped(p);
            else if(std::abs(p.x())>5||std::abs(p.y())>5)return;
        }
        const bool closePolygon=closed && points.size()>2;
        out.shapes.append({s.id,std::move(points),color,filled,width,closePolygon,outputWidth,s.instanceIndex});
    }
};
// Physical-length offsets expressed in UV. This preserves polygon proportions
// on tall/wide mapped surfaces without coupling the generator to Canvas.
QPointF metric(const Surface &s,QPointF p) {
    const double aspect=std::isfinite(s.aspect)?std::clamp(s.aspect,.1,10.0):1.0;
    if(aspect>=1) p.setX(p.x()/aspect);else p.setY(p.y()*aspect);
    return p;
}
QPolygonF regular(const Surface &s,QPointF center,double radius,int sides,double angle) {
    QPolygonF p;
    for(int i=0;i<sides;++i) {
        const double a=angle+2*pi*i/sides;
        p.append(center+metric(s,{std::cos(a)*radius,std::sin(a)*radius}));
    }
    return p;
}
QPointF perimeter(double position,double inset=0) {
    const double t=fract(position)*4;
    const double span=1-2*inset;
    if(t<1) return {inset+t*span,inset};
    if(t<2) return {1-inset,inset+(t-1)*span};
    if(t<3) return {1-inset-(t-2)*span,1-inset};
    return {inset,1-inset-(t-3)*span};
}
struct Stop {
    int index=0;
    QPointF entry{0,.5},exit{1,.5};
    QPointF entryBend{-1,-1},exitBend{-1,-1};
};
struct Portal {QPointF exit,entry,direction;bool found=false;};
Portal widestPortal(const QPolygonF &a,const QPolygonF &b) {
    QPointF centerA,centerB;
    for(const auto &p:a) centerA+=p/4;
    for(const auto &p:b) centerB+=p/4;
    Portal best;double widest=0,shortest=std::numeric_limits<double>::max();
    for(int i=0;i<4;++i) for(int j=0;j<4;++j) {
        const QPointF a0=a[i],a1=a[(i+1)%4],b0=b[j],b1=b[(j+1)%4];
        const QPointF edgeA=normalized(a1-a0),edgeB=normalized(b1-b0);
        if(lengthSquared(edgeA)<.5 || lengthSquared(edgeB)<.5 || std::abs(dot(edgeA,edgeB))<.5) continue;
        QPointF normalA(edgeA.y(),-edgeA.x()),normalB(edgeB.y(),-edgeB.x());
        if(dot(normalA,centerA-(a0+a1)/2)>0) normalA=-normalA;
        if(dot(normalB,centerB-(b0+b1)/2)>0) normalB=-normalB;
        if(dot(normalA,normalB)>-.35 || dot(normalA,centerB-centerA)<=1e-12 || dot(normalB,centerA-centerB)<=1e-12) continue;
        const QPointF tangent=normalized(edgeA+edgeB*(dot(edgeA,edgeB)<0?-1:1));
        const double pa0=dot(a0,tangent),pa1=dot(a1,tangent),pb0=dot(b0,tangent),pb1=dot(b1,tangent);
        const double low=std::max(std::min(pa0,pa1),std::min(pb0,pb1));
        const double high=std::min(std::max(pa0,pa1),std::max(pb0,pb1));
        const double width=high-low;
        if(width<=1e-9) continue; // A corner-only neighbour has no wide opening.
        const double middle=(low+high)/2;
        const QPointF exit=mix(a0,a1,(middle-pa0)/(pa1-pa0));
        const QPointF entry=mix(b0,b1,(middle-pb0)/(pb1-pb0));
        const double distance=lengthSquared(entry-exit);
        if(width>widest+1e-12 || (std::abs(width-widest)<=1e-12 && distance<shortest)) {
            widest=width;shortest=distance;best={exit,entry,normalized(normalA-normalB),true};
        }
    }
    return best;
}
QVector<Stop> tour(const QVector<Surface> &surfaces,quint32 seed) {
    const int count=int(surfaces.size());
    QVector<Stop> result;if(!count) return result;
    QVector<QVector<QPointF>> mapped(count);
    QVector<QTransform> inverses(count);
    QVector<QPolygonF> boundaries(count);
    for(int i=0;i<count;++i) {
        QTransform transform;
        const QPolygonF square{{0,0},{1,0},{1,1},{0,1}};
        const bool projective=surfaces[i].boundary.size()==4 && QTransform::quadToQuad(square,surfaces[i].boundary,transform);
        if(!projective) transform=QTransform();
        inverses[i]=transform.inverted();
        for(const auto &corner:square) boundaries[i]<<transform.map(corner);
        for(int k=0;k<boundarySamples;++k) {
            const QPointF local=perimeter(double(k)/boundarySamples);
            QPointF point=projective?transform.map(local):local;
            if(!std::isfinite(point.x()) || !std::isfinite(point.y())) point=local;
            mapped[i].append(point);
        }
    }
    QVector<bool> visited(count,false);
    int current=0;
    Stop active{current,perimeter(random(seed,0)),{1,.5}};
    for(int step=0;step<count;++step) {
        visited[current]=true;
        int next=-1,exitIndex=0,entryIndex=0;
        double closest=std::numeric_limits<double>::max();
        // A greedy visual tour: nearest remaining surface, then closest sampled
        // boundary pair. IDs have already been sorted for stable tie breaking.
        for(int candidate=0;candidate<count;++candidate) {
            if(visited[candidate]) continue;
            for(int a=0;a<boundarySamples;++a) for(int b=0;b<boundarySamples;++b) {
                const double distance=lengthSquared(mapped[current][a]-mapped[candidate][b]);
                if(distance<closest-1e-12) {closest=distance;next=candidate;exitIndex=a;entryIndex=b;}
            }
        }
        active.exit=next<0?perimeter(random(seed,step+17)):perimeter(double(exitIndex)/boundarySamples);
        QPointF entry=perimeter(double(entryIndex)/boundarySamples),entryBend(-1,-1);
        if(next>=0) {
            const auto portal=widestPortal(boundaries[current],boundaries[next]);
            if(portal.found) {
                QPointF exitMapped=portal.exit,entryMapped=portal.entry;
                const QPointF middle=(exitMapped+entryMapped)/2;
                const QPointF localA=inverses[current].map(middle),localB=inverses[next].map(middle);
                // Overlapping panels share a single point inside their overlap.
                const auto inside=[](const QPointF &p){return p.x()>=0 && p.x()<=1 && p.y()>=0 && p.y()<=1;};
                if(inside(localA)&&inside(localB)) exitMapped=entryMapped=middle;
                active.exit=clipped(inverses[current].map(exitMapped));entry=clipped(inverses[next].map(entryMapped));
                active.exitBend=potatoPortalBend(inverses[current],exitMapped,active.exit,-portal.direction);
                entryBend=potatoPortalBend(inverses[next],entryMapped,entry,portal.direction);
            }
        }
        result.append(active);
        if(next<0) break;
        current=next;active={current,entry,{1,.5},entryBend,{-1,-1}};
    }
    return result;
}
const QVector<Stop> &cachedTour(const QVector<Surface> &surfaces,quint32 seed) {
    // Geometry edits change the key, while advancing phase preserves the route.
    // The GUI scene computes one frame on its thread; editor/output share it.
    struct Cache {QVector<Surface> surfaces;quint32 seed=0;QVector<Stop> stops;};
    static thread_local Cache cache;
    bool same=cache.seed==seed && cache.surfaces.size()==surfaces.size();
    if(same) for(qsizetype i=0;i<surfaces.size();++i) {
        if(cache.surfaces[i].id!=surfaces[i].id || cache.surfaces[i].instanceIndex!=surfaces[i].instanceIndex || cache.surfaces[i].boundary!=surfaces[i].boundary) {same=false;break;}
    }
    if(!same) {cache.surfaces=surfaces;cache.seed=seed;cache.stops=tour(surfaces,seed);}
    return cache.stops;
}
QPointF path(const Stop &stop,double t,quint32 seed) {
    t=unit(t);
    const auto entry=stop.entry,exit=stop.exit;
    // Linked openings use a common mapped heading; unlinked endpoints retain
    // seeded interior bends. The lateral wave has zero endpoint derivative.
    const QPointF a=stop.entryBend.x()>=0?stop.entryBend:QPointF(.28+.18*random(seed,2),.22+.28*random(seed,3));
    const QPointF b=stop.exitBend.x()>=0?stop.exitBend:QPointF(.52+.2*random(seed,4),.5+.26*random(seed,5));
    const double q=1-t;
    QPointF p=entry*(q*q*q)+a*(3*q*q*t)+b*(3*q*t*t)+exit*(t*t*t);
    const double envelope=std::sin(pi*t);
    const double wave=envelope*envelope*std::sin(3*pi*t+random(seed,6)*2*pi)*.075;
    p+=QPointF(wave,-wave*.7);
    return clipped(p);
}
struct Motion {
    QVector<Stop> stops;
    QVector<QVector<double>> lengths;
    QVector<QVector<QPointF>> pixels;
    QVector<double> offsets;
    double total=0;
};
const Motion &cachedMotion(const QVector<Surface> &surfaces,quint32 seed) {
    struct Cache {QVector<Surface> surfaces;quint32 seed=0;Motion motion;};
    static thread_local Cache cache;
    bool same=cache.seed==seed&&cache.surfaces.size()==surfaces.size();
    for(qsizetype i=0;same&&i<surfaces.size();++i){const auto &a=cache.surfaces[i],&b=surfaces[i];
        same=a.id==b.id&&a.instanceIndex==b.instanceIndex&&a.boundary==b.boundary&&a.projection==b.projection&&a.cells==b.cells&&a.mesh==b.mesh;}
    if(same)return cache.motion;
    cache.surfaces=surfaces;cache.seed=seed;auto &m=cache.motion;m={};m.stops=cachedTour(surfaces,seed);
    for(const auto &stop:m.stops){
        const auto &s=surfaces[stop.index];const auto routeSeed=idSeed(s.id,seed);
        QVector<double> lengths{0};QVector<QPointF> pixels{mappedPoint(s,path(stop,0,routeSeed))};
        for(int i=1;i<=96;++i){pixels<<mappedPoint(s,path(stop,double(i)/96,routeSeed));lengths<<lengths.back()+std::sqrt(lengthSquared(pixels.back()-pixels[pixels.size()-2]));}
        m.offsets<<m.total;m.total+=std::max(.001,lengths.back());m.lengths<<lengths;m.pixels<<pixels;
    }
    m.offsets<<m.total;return m;
}
// Quintic acceleration only at the beginning/end of the whole tour; no pause
// or change of speed at a panel boundary. Arc length accounts for actual mesh.
double travel(double t){t=unit(t);return t*t*t*(10+t*(-15+6*t));}
double travelTime(double distance,double total,double duration){
    double low=0,high=1;for(int i=0;i<24;++i){const double middle=(low+high)/2;if(travel(middle)*total<distance)low=middle;else high=middle;}return (low+high)*.5*duration;
}
struct Pose {int stop=0;double t=0;QPointF uv,pixel,direction;};
Pose pose(const Motion &m,const QVector<Surface> &surfaces,quint32 seed,double distance,int forced=-1){
    const int index=forced>=0?forced:std::clamp(int(std::upper_bound(m.offsets.begin(),m.offsets.end(),distance)-m.offsets.begin())-1,0,int(m.stops.size())-1);
    const auto &lengths=m.lengths[index];const double d=std::clamp(distance-m.offsets[index],0.0,lengths.back());
    const int sample=std::clamp(int(std::upper_bound(lengths.begin(),lengths.end(),d)-lengths.begin())-1,0,int(lengths.size())-2);
    const double t=(sample+(d-lengths[sample])/std::max(1e-9,lengths[sample+1]-lengths[sample]))/96;
    const auto &stop=m.stops[index];const auto &s=surfaces[stop.index];const auto routeSeed=idSeed(s.id,seed);
    const auto uv=path(stop,t,routeSeed);const auto direction=normalized(mappedPoint(s,path(stop,t+.001,routeSeed))-mappedPoint(s,path(stop,t-.001,routeSeed)));
    return {index,t,uv,mappedPoint(s,uv),direction};
}
QPolygonF pixelPolygon(const Surface &s,QPointF center,double radius,int sides,double angle,double stretch=1){
    QPolygonF p;for(int i=0;i<sides;++i){const double a=2*pi*i/sides;const QPointF v(std::cos(a)*radius*stretch,std::sin(a)*radius/stretch);
        const QPointF rotated(v.x()*std::cos(angle)-v.y()*std::sin(angle),v.x()*std::sin(angle)+v.y()*std::cos(angle));p<<center+pixelOffset(s,center,rotated);}return p;
}
void snake(Builder &builder,const QVector<Surface> &surfaces,const Motion &m,const Settings &settings,double distance,double opacity){
    constexpr int segments=36;const double tailLength=settings.snakeWidth*7.5,step=tailLength/segments;
    auto ribbon=[&](double back,double front,double radiusBack,double radiusFront,int stop){
        if(front<=back||builder.out.shapes.size()>=maxShapes-3)return;const auto a=pose(m,surfaces,settings.seed,back,stop),b=pose(m,surfaces,settings.seed,front,stop);
        const auto &s=surfaces[m.stops[stop].index];
        const QPointF na=pixelOffset(s,a.uv,{-a.direction.y()*radiusBack,a.direction.x()*radiusBack});
        const QPointF nb=pixelOffset(s,b.uv,{-b.direction.y()*radiusFront,b.direction.x()*radiusFront});
        builder.add(s,{a.uv+na,b.uv+nb,b.uv-nb,a.uv-na},ink(settings.palette,0,opacity*.32),true,.0045,true,.8);
    };
    for(int j=segments-1;j>=0;--j){
        const double front=distance-j*step,back=std::max(0.0,front-step);if(front<=0)continue;
        const double rf=settings.snakeWidth*.5*(.09+.91*std::pow(1-double(j)/segments,.85));
        const double rb=settings.snakeWidth*.5*(.09+.91*std::pow(1-double(j+1)/segments,.85));
        const auto a=pose(m,surfaces,settings.seed,back),b=pose(m,surfaces,settings.seed,front);
        if(a.stop==b.stop)ribbon(back,front,rb,rf,a.stop);
        else for(int stop=a.stop;stop<=b.stop;++stop){const double lo=std::max(back,m.offsets[stop]),hi=std::min(front,m.offsets[stop+1]);
            const double f0=(lo-back)/step,f1=(hi-back)/step;ribbon(lo,hi,rb+(rf-rb)*f0,rb+(rf-rb)*f1,stop);}
        if(j%6==2&&builder.out.shapes.size()<maxShapes-3){const auto &s=surfaces[m.stops[b.stop].index];builder.add(s,pixelPolygon(s,b.uv,rf*.38,3,std::atan2(b.direction.y(),b.direction.x())),ink(settings.palette,2,opacity*.48),false,.0018,true,.8);}
    }
    const auto head=pose(m,surfaces,settings.seed,distance);const auto &s=surfaces[m.stops[head.stop].index];
    const double angle=std::atan2(head.direction.y(),head.direction.x());
    const auto polygon=pixelPolygon(s,head.uv,settings.snakeWidth*.54,3,angle);
    // Duplicate only the portion crossing a touching/overlapping opening.
    // UV clipping in the renderer leaves real physical gaps completely dark.
    for(int neighbour:{head.stop-1,head.stop+1})if(neighbour>=0&&neighbour<m.stops.size()){
        const int edge=std::max(neighbour,head.stop);if(std::abs(distance-m.offsets[edge])>settings.snakeWidth*1.4)continue;
        const auto &other=surfaces[m.stops[neighbour].index];
        const auto portal=neighbour<head.stop?m.stops[neighbour].exit:m.stops[neighbour].entry;
        const auto currentPortal=neighbour<head.stop?m.stops[head.stop].entry:m.stops[head.stop].exit;
        if(std::sqrt(lengthSquared(mappedPoint(other,portal)-mappedPoint(s,currentPortal)))>.75)continue;
        QPolygonF copy;for(int i=0;i<polygon.size();++i){const double a=angle+2*pi*i/3;
            const QPointF pixel=head.pixel+QPointF(std::cos(a),std::sin(a))*settings.snakeWidth*.54;
            copy<<portal+pixelOffset(other,portal,pixel-mappedPoint(other,portal));}
        builder.add(other,copy,ink(settings.palette,0,opacity*.92),false,.0055,true,1.6);
    }
    builder.add(s,polygon,ink(settings.palette,0,opacity*.92),false,.0055,true,1.6);
}
struct Cell {QPointF uv;double distance=0,lateral=0;};
const QVector<QVector<Cell>> &cellLayout(const QVector<Surface> &surfaces,const Motion &m,const Settings &settings,int budget){
    struct Cache {QVector<Surface> surfaces;int size=0,density=0,budget=0;quint32 seed=0;QVector<QVector<Cell>> cells;};static thread_local Cache cache;
    bool same=cache.size==settings.cellSize&&cache.density==settings.density&&cache.budget==budget&&cache.seed==settings.seed&&cache.surfaces.size()==surfaces.size();
    for(qsizetype i=0;same&&i<surfaces.size();++i){const auto &a=cache.surfaces[i],&b=surfaces[i];same=a.id==b.id&&a.instanceIndex==b.instanceIndex&&a.boundary==b.boundary&&a.projection==b.projection&&a.cells==b.cells&&a.mesh==b.mesh;}
    if(same)return cache.cells;
    cache.surfaces=surfaces;cache.size=settings.cellSize;cache.density=settings.density;cache.budget=budget;cache.seed=settings.seed;cache.cells.clear();
    const double spacing=settings.cellSize*1.8;
    for(int stop=0;stop<m.stops.size();++stop){const auto &s=surfaces[m.stops[stop].index];QVector<Cell> candidates;
        const auto rect=s.boundary.boundingRect();const int columns=std::clamp(int(rect.width()/spacing),1,128),rows=std::clamp(int(rect.height()/spacing),1,128);
        const QPointF origin=rect.center()-QPointF((columns-1)*spacing/2,(rows-1)*spacing/2);
        for(int row=0;row<rows;++row)for(int col=0;col<columns;++col){const QPointF pixel=origin+QPointF(col*spacing,row*spacing);QPointF uv;
            if(!localPoint(s,pixel,uv))continue;
            Cell cell{uv,0,std::numeric_limits<double>::max()};
            for(int k=0;k<m.pixels[stop].size();++k){const double lateral=std::sqrt(lengthSquared(pixel-m.pixels[stop][k]));if(lateral<cell.lateral){cell.lateral=lateral;cell.distance=m.offsets[stop]+m.lengths[stop][k];}}
            candidates<<cell;
        }
        QVector<Cell> cells;const int limit=std::min({int(candidates.size()),settings.density,std::max(0,budget)});
        for(int i=0;i<limit;++i)cells<<candidates[int((i+.5)*candidates.size()/limit)];cache.cells<<cells;
    }
    return cache.cells;
}
void reactiveCells(Builder &builder,const Surface &s,const QVector<Cell> &cells,const Settings &settings,const Motion &m,double phaseTime,double duration,double time,double alpha){
    for(int i=0;i<cells.size();++i){const auto &cell=cells[i];
        const double age=phaseTime-travelTime(cell.distance,m.total,duration)-cell.lateral/220-.08;
        const double response=age>=0&&age<3?smooth(age/.45)*(1-smooth((age-.9)/1.7))*std::exp(-age*.35)*std::exp(-cell.lateral/(settings.cellSize*3.0)):0;
        const double angle=pi/4+response*.68+std::sin(time*.36+cell.uv.x()*4+cell.uv.y()*3)*.025;
        builder.add(s,pixelPolygon(s,cell.uv,settings.cellSize/std::sqrt(2.0),4,angle,1+response*.75),
                    ink(settings.palette,i%11==0?1:0,alpha*(.17+response*.48)),false,.0016,true,1.0+response*.6);
    }
}
void trace(Builder &builder,const Surface &s,const Settings &settings,double time,double alpha) {
    const quint32 seed=idSeed(s.id,settings.seed);
    const double start=fract(time*.027+random(seed,20));
    for(int i=0;i<3;++i) {
        QPolygonF points;
        for(int k=0;k<=5;++k) points<<perimeter(start+i/3.0+k*.016,.07);
        builder.add(s,points,ink(settings.palette,i,alpha),false,.0021,false);
    }
}
void fragments(Builder &builder,const Surface &s,const Stop &stop,const Settings &settings,
               double visitedProgress,double age,double time,int budget,bool overload,double fade,double rebootProgress=-1) {
    if(visitedProgress<=0 || budget<=0) return;
    const quint32 seed=idSeed(s.id,settings.seed);
    const int count=std::min(budget,std::clamp(settings.density/2,8,40));
    for(int i=0;i<count;++i) {
        const double birth=.06+.8*random(seed,i+100);
        if(visitedProgress<birth) continue;
        const double localAge=age+(visitedProgress-birth)*2.8;
        const double settled=smooth(localAge/2.2);
        QPointF origin=path(stop,birth,seed);
        QPointF destination=perimeter(random(seed,i+160),.1+.035*random(seed,i+200));
        const QPointF control=mix(origin,destination,.5)+QPointF(.07*std::sin(i*2.4),.06*std::cos(i*1.7));
        const double q=1-settled;
        QPointF center=origin*(q*q)+control*(2*q*settled)+destination*(settled*settled);
        const double pulse=std::sin(time*1.4+i*.83)*.5+.5;
        center+=metric(s,{std::sin(time*.7+i)*.0035*settled,std::cos(time*.65+i)*.0035*settled});
        double rotation=random(seed,i+240)*2*pi+time*.12*(1-settled);
        double radius=(.011+.012*random(seed,i+280))*(.88+.17*pulse);
        if(overload) {
            const double strength=std::clamp(settings.glitch,0,100)/100.0;
            const double burst=.5+.5*std::sin(time*23+i*1.31);
            center+=metric(s,{std::sin(time*17+i)*.065*strength*burst,std::cos(time*19+i)*.038*strength*burst});
            rotation+=strength*std::sin(time*13+i)*.7;
            radius*=1+.35*strength*burst;
        }
        if(rebootProgress>=0) {
            const double assemble=smooth(rebootProgress/.42)*(1-smooth((rebootProgress-.7)/.3));
            const int columns=(count+1)/2;
            const QPointF tile(.18+.64*(i%columns+.5)/columns,
                               .5+metric(s,{0,(i/columns-.5)*.055}).y());
            center=mix(center,tile,assemble);
            rotation=rotation*(1-assemble)+(pi/4)*assemble;
            radius=radius*(1-assemble)+.014*assemble;
        }
        const int sides=random(seed,i+320)<.5?3:4;
        const auto shape=settings.effect==1?pixelPolygon(s,clipped(center),(5+5*random(seed,i+280))*(.88+.17*pulse),sides,rotation):regular(s,center,radius,sides,rotation);
        builder.add(s,shape,ink(settings.palette,i%5==0?2:i%2,(.36+.24*pulse)*fade),i%4==0,.0034,true,settings.effect==1?.85:0);
        if(overload && settings.glitch>0 && i%4==0 && builder.out.shapes.size()<maxShapes) {
            QPolygonF echo=shape; const auto offset=metric(s,{.008*std::sin(time*27+i),.004});
            for(auto &point:echo) point+=offset;
            builder.add(s,echo,ink(settings.palette,1,.28*fade*settings.glitch/100.0),false,.0017);
        }
    }
}
void field(Builder &builder,const Surface &s,const Settings &settings,double time,int budget,double alpha,bool focus) {
    if(budget<=0) return;
    const quint32 seed=idSeed(s.id,settings.seed);
    if(budget<7) {
        builder.add(s,regular(s,{.5,.5},.09*(1+.1*std::sin(time*.8)),6,pi/6),ink(settings.palette,0,alpha*.45),false,.002);
        if(budget>=4) trace(builder,s,settings,time,alpha*.64);
        return;
    }
    // A sparse breathing hex/triangle field with a shared travelling phase.
    const int cells=std::min(std::max(0,budget-7),std::clamp(settings.density,8,80));
    const int columns=std::max(2,int(std::ceil(std::sqrt(std::max(1,cells)*std::clamp(s.aspect,.35,3.0)))));
    const int rows=std::max(1,(cells+columns-1)/columns);
    for(int i=0;i<cells;++i) {
        const int row=i/columns,column=i%columns;
        const double x=(column+.55+(row%2)*.23)/(columns+.4);
        const double y=(row+.6)/(rows+.2);
        const QPointF center(unit(x),unit(y));
        const double wave=.5+.5*std::sin(time*.83-center.x()*5-center.y()*4+random(seed,i+400)*.6);
        const double radius=std::min(.052,.28/std::max(columns,rows))*(.7+.26*wave);
        const int sides=i%5==0?3:6;
        builder.add(s,regular(s,center,radius,sides,pi/6+std::sin(time*.22+i)*.08),
                    ink(settings.palette,i%9==0?2:i%2,alpha*(.15+.45*wave)),false,.0016+.0005*wave);
    }
    if(budget>=4) trace(builder,s,settings,time,alpha*.64);
    if(focus && budget>=7) {
        const double scan=fract(time*.075);
        const double band=.018;
        builder.add(s,{{.07,scan-band},{.93,scan-band},{.93,scan+band},{.07,scan+band}},ink(settings.palette,0,.11*alpha),true,.0014);
        builder.add(s,{{.08,scan},{.92,scan}},ink(settings.palette,0,.65*alpha),false,.002);
        const double sweep=fract(time*.045+.38);
        builder.add(s,{{sweep,.08},{sweep,.92}},ink(settings.palette,1,.23*alpha),false,.0014);
    }
}

// DevFest artwork is authored in output pixels. Clip each convex part against
// the actual projected mesh triangles, then invert that triangle. Unlike a
// centre-Jacobian approximation this keeps eyes, circles and limbs their real
// size even when they straddle an aggressively warped mesh cell.
struct ArtTriangle {QPolygonF pixels;QPointF source[3],uv[3];QRectF bounds;};
struct ArtPanel {QTransform inverse;QPolygonF boundary;QVector<ArtTriangle> triangles;bool valid=false,regular=true;};
const QVector<ArtPanel> &artPanels(const QVector<Surface> &surfaces) {
    struct Cache {QVector<Surface> surfaces;QVector<ArtPanel> panels;};static thread_local Cache cache;
    bool same=cache.surfaces.size()==surfaces.size();
    for(int i=0;same&&i<surfaces.size();++i){const auto &a=cache.surfaces[i],&b=surfaces[i];same=a.id==b.id&&a.instanceIndex==b.instanceIndex&&a.projection==b.projection&&a.boundary==b.boundary&&a.cells==b.cells&&a.mesh==b.mesh;}
    if(same)return cache.panels;
    cache.surfaces=surfaces;cache.panels.clear();
    for(const auto &s:surfaces){
        ArtPanel panel;panel.inverse=s.projection.inverted(&panel.valid);
        const bool mesh=s.cells>=1&&s.cells<=16&&s.mesh.size()==(s.cells+1)*(s.cells+1);
        for(int i=0;mesh&&panel.regular&&i<s.mesh.size();++i)panel.regular=DevFest::length(s.mesh[i]-QPointF(double(i%(s.cells+1))/s.cells,double(i/(s.cells+1))/s.cells))<1e-10;
        for(const auto uv:QPolygonF{{0,0},{1,0},{1,1},{0,1}})panel.boundary<<mappedPoint(s,uv);
        if(mesh&&!panel.regular)for(int y=0;y<s.cells;++y)for(int x=0;x<s.cells;++x)for(int half=0;half<2;++half){
            const int a=y*(s.cells+1)+x,indices[3]={a,half?a+s.cells+2:a+1,half?a+s.cells+1:a+s.cells+2};
            ArtTriangle triangle;
            for(int k=0;k<3;++k){const int index=indices[k];triangle.source[k]=s.mesh[index];triangle.uv[k]={double(index%(s.cells+1))/s.cells,double(index/(s.cells+1))/s.cells};triangle.pixels<<s.projection.map(triangle.source[k]);}
            triangle.bounds=triangle.pixels.boundingRect();
            if(std::abs(DevFest::cross(triangle.source[1]-triangle.source[0],triangle.source[2]-triangle.source[0]))>1e-12)panel.triangles<<triangle;
        }
        cache.panels<<panel;
    }
    return cache.panels;
}
QPolygonF artClip(QPolygonF polygon,const QPolygonF &clip) {
    double area=0;for(int i=0;i<clip.size();++i)area+=DevFest::cross(clip[i],clip[(i+1)%clip.size()]);
    const double winding=area>=0?1:-1;
    for(int edge=0;edge<clip.size()&&!polygon.isEmpty();++edge){
        QPolygonF next;const auto a=clip[edge],delta=clip[(edge+1)%clip.size()]-a;
        auto previous=polygon.back();double oldDistance=winding*DevFest::cross(delta,previous-a);
        for(const auto &current:polygon){
            const double distance=winding*DevFest::cross(delta,current-a);
            if((distance>=-1e-8)!=(oldDistance>=-1e-8))next<<previous+(current-previous)*(oldDistance/(oldDistance-distance));
            if(distance>=-1e-8)next<<current;
            previous=current;oldDistance=distance;
        }
        polygon=std::move(next);
    }
    return polygon;
}
struct Art {
    Frame &out;const QVector<Surface> &surfaces;const QVector<ArtPanel> &panels;const Settings &settings;
    QVector<int> targets;
    QColor color(int role,double alpha=1) const {
        // Original uses the four Google colours with quiet paper/ink tones.
        // Alternate palettes remain controls on the same artwork.
        static const QColor colors[]={QColor(66,133,244),QColor(234,67,53),QColor(251,188,5),QColor(248,250,253),QColor(32,33,36),QColor(210,227,252),QColor(52,168,83),QColor(225,239,227),QColor(255,243,205),QColor(252,225,221)};
        QColor c=colors[std::clamp(role,0,9)];
        if(settings.palette!=0&&role!=3&&role!=4){
            c=ink(settings.palette,role==6?0:role,1);
            if(role==5||role>=7){c.setRedF(.82+.18*c.redF());c.setGreenF(.82+.18*c.greenF());c.setBlueF(.82+.18*c.blueF());}
        }
        const double light=std::clamp(settings.brightness,0,100)/100.0;
        c.setRedF(c.redF()*light);c.setGreenF(c.greenF()*light);c.setBlueF(c.blueF()*light);c.setAlphaF(unit(alpha));return c;
    }
    void emitPolygon(int index,QPolygonF points,QColor c) {
        if(points.size()<3||out.shapes.size()>=maxShapes)return;
        double area=0;for(int i=0;i<points.size();++i){const auto point=points[i];if(!std::isfinite(point.x())||!std::isfinite(point.y()))return;area+=DevFest::cross(point,points[(i+1)%points.size()]);}
        if(std::abs(area)<1e-12)return;
        for(auto &p:points)p=clipped(p);
        const auto &surface=surfaces[index];out.shapes<<Primitive{surface.id,std::move(points),c,true,0,true,0,surface.instanceIndex};
    }
    void polygon(const QPolygonF &points,int role,double alpha=1) {
        if(points.size()<3||alpha<=.002||out.shapes.size()>=maxShapes)return;
        const auto c=color(role,alpha);const auto bounds=points.boundingRect();
        for(const int index:targets){
            if(index<0||index>=surfaces.size())continue;
            const auto &panel=panels[index];if(!panel.valid)continue;
            if(panel.regular){
                if(!bounds.intersects(panel.boundary.boundingRect()))continue;
                const auto clippedPixels=artClip(points,panel.boundary);QPolygonF uv;
                for(const auto &point:clippedPixels)uv<<panel.inverse.map(point);
                emitPolygon(index,std::move(uv),c);
            }else for(const auto &triangle:panel.triangles){
                if(!bounds.intersects(triangle.bounds))continue;
                const auto clippedPixels=artClip(points,triangle.pixels);if(clippedPixels.size()<3)continue;
                const auto a=triangle.source[1]-triangle.source[0],b=triangle.source[2]-triangle.source[0];const double determinant=DevFest::cross(a,b);QPolygonF uv;
                for(const auto &point:clippedPixels){const auto offset=panel.inverse.map(point)-triangle.source[0];const double u=DevFest::cross(offset,b)/determinant,v=DevFest::cross(a,offset)/determinant;uv<<triangle.uv[0]+(triangle.uv[1]-triangle.uv[0])*u+(triangle.uv[2]-triangle.uv[0])*v;}
                emitPolygon(index,std::move(uv),c);
            }
        }
    }
    void ellipse(QPointF center,double rx,double ry,int role,double alpha=1,double angle=0,int sides=20) {
        QPolygonF shape;const double ca=std::cos(angle),sa=std::sin(angle);
        for(int i=0;i<sides;++i){const double t=2*pi*i/sides,x=rx*std::cos(t),y=ry*std::sin(t);shape<<center+QPointF(x*ca-y*sa,x*sa+y*ca);}polygon(shape,role,alpha);
    }
    void line(QPointF a,QPointF b,double width,int role,double alpha=1) {
        if(width<=0||DevFest::length(b-a)<1e-6)return;
        const auto direction=DevFest::direction(b-a);const QPointF normal(-direction.y()*width/2,direction.x()*width/2);
        polygon({a+normal,b+normal,b-normal,a-normal},role,alpha);
    }
    void stroke(const QPolygonF &points,double width,int role,double alpha=1,bool closed=false) {
        for(int i=1;i<points.size();++i)line(points[i-1],points[i],width,role,alpha);
        if(closed&&points.size()>2)line(points.back(),points.front(),width,role,alpha);
    }
};
struct Glyph {
    Art &art;QPointF origin;double size=100,angle=0,flip=1,squash=1,alpha=1;
    QPointF point(QPointF p) const {p={p.x()*flip*size,p.y()*squash*size};const double ca=std::cos(angle),sa=std::sin(angle);return origin+QPointF(p.x()*ca-p.y()*sa,p.x()*sa+p.y()*ca);}
    void polygon(QPolygonF p,int role,double opacity=1) {for(auto &v:p)v=point(v);art.polygon(p,role,alpha*opacity);}
    void box(double x,double y,double w,double h,int role,double opacity=1) {polygon({{x,y},{x+w,y},{x+w,y+h},{x,y+h}},role,opacity);}
    void ellipse(QPointF center,double rx,double ry,int role,double opacity=1,int sides=18) {
        QPolygonF p;for(int i=0;i<sides;++i){const double t=2*pi*i/sides;p<<center+QPointF(rx*std::cos(t),ry*std::sin(t));}polygon(p,role,opacity);
    }
    void line(QPointF a,QPointF b,double width,int role,double opacity=1) {art.line(point(a),point(b),width*size,role,alpha*opacity);}
    void stroke(QPolygonF points,double width,int role,double opacity=1,bool closed=false) {for(auto &p:points)p=point(p);art.stroke(points,width*size,role,alpha*opacity,closed);}
    void roundBox(double x,double y,double w,double h,double radius,int role,double opacity=1) {
        if(w<=0||h<=0)return;
        const double r=std::min({radius,w*.5,h*.5});
        const QPointF corners[]={{x+w-r,y+r},{x+w-r,y+h-r},{x+r,y+h-r},{x+r,y+r}};
        QPolygonF p;for(int corner=0;corner<4;++corner)for(int i=0;i<=4;++i){const double a=(corner-1)*pi/2+i*pi/8;p<<corners[corner]+QPointF(std::cos(a),std::sin(a))*r;}polygon(p,role,opacity);
    }
    void capsule(QPointF a,QPointF b,double width,int role,double opacity=1) {
        if(width<=0)return;
        const double heading=std::atan2(b.y()-a.y(),b.x()-a.x());QPolygonF p;
        for(int i=0;i<=6;++i){const double t=heading-pi/2+i*pi/6;p<<b+QPointF(std::cos(t),std::sin(t))*(width*.5);}
        for(int i=0;i<=6;++i){const double t=heading+pi/2+i*pi/6;p<<a+QPointF(std::cos(t),std::sin(t))*(width*.5);}polygon(p,role,opacity);
    }
    void softShape(QPointF center,double rx,double ry,double square,double rotation,int role,double opacity=1) {
        const double exponent=2/(2+4*unit(square)),ca=std::cos(rotation),sa=std::sin(rotation);QPolygonF p;
        for(int i=0;i<20;++i){const double t=2*pi*i/20,c=std::cos(t),s=std::sin(t),x=rx*std::copysign(std::pow(std::abs(c),exponent),c),y=ry*std::copysign(std::pow(std::abs(s),exponent),s);p<<center+QPointF(x*ca-y*sa,x*sa+y*ca);}polygon(p,role,opacity);
    }
};
// Spatial poses overshoot and settle; fades continue to use bounded smooth().
// These analytic springs depend only on the route clock, including on seek.
double artSpring(double t) {
    t=unit(t);const auto response=[](double v){return 1-std::exp(-7*v)*(std::cos(11*v)+7.0/11*std::sin(11*v));};return response(t)/response(1);
}
double artKick(double t) {t=unit(t);return std::sin(2*pi*t)*(1-t)*(1-t);}
double artBlink(double time,double offset=0) {
    const double t=fract(time/4.7+offset);return 1-.92*smooth((t-.91)/.025)*(1-smooth((t-.945)/.03));
}
void artBurst(Glyph &g,double amount,int role,double radius=.5) {
    if(amount<=.002)return;
    for(int i=0;i<4;++i){const double angle=pi/4+i*pi/2;const QPointF ray(std::cos(angle),std::sin(angle));g.capsule(ray*(radius+.10*(1-amount)),ray*(radius+.08+.18*(1-amount)),.025,role,amount);}
}
void targetVisit(Art &art,const DevFest::Route &route,const DevFest::Sample &sample,bool both=true) {
    art.targets={route.stops[sample.stop].surface};
    if(both&&sample.next!=sample.stop)art.targets<<route.stops[sample.next].surface;
}
void portal(Art &art,QPointF point,QPointF heading,double size,double opening,int role=1) {
    if(opening<.01)return;
    const double angle=std::atan2(heading.y(),heading.x());
    Glyph g{art,point,size,angle,1,1,opening};
    const double height=.14+.38*artSpring(opening),width=.14+.035*artSpring(opening);
    // Segmented solid ribbons leave the centre and unmapped gap transparent.
    for(int i=0;i<12;++i){
        const double a=2*pi*i/12+.025,b=2*pi*(i+1)/12-.025;
        const int color=i==2?2:i==5?6:i==8?1:i<6?role:5;
        g.polygon({{(width+.026)*std::cos(a),(height+.026)*std::sin(a)},{(width+.026)*std::cos(b),(height+.026)*std::sin(b)},{(width-.026)*std::cos(b),(height-.026)*std::sin(b)},{(width-.026)*std::cos(a),(height-.026)*std::sin(a)}},color);
    }
    g.capsule({-.25,-.16},{-.25,-.05},.045,3,.85);g.capsule({-.25,.05},{-.25,.16},.045,3,.85);
    g.ellipse({.25,-.32},.032,.032,2);g.ellipse({.25,.32},.032,.032,6);
}
void courierBody(Glyph &g,double time,double activity,double crouch,double look,bool airborne) {
    const double step=airborne?.13:std::sin(time*9)*(.008+.077*activity),blink=artBlink(time);
    const double follow=std::sin(time*2.3-.6)*.02+std::sin(time*9-.6)*.01*activity;
    g.roundBox(-.40,-.04,.20,.33,.075,1);g.roundBox(-.405,-.06,.21,.09,.04,9);
    g.capsule({-.15,.22},{-.18-step,.40-crouch*.08},.10,0);g.capsule({.14,.22},{.19+step,.40-crouch*.08},.10,0);
    g.roundBox(-.30-step,.37-crouch*.08,.24,.11,.055,0);g.roundBox(.09+step,.37-crouch*.08,.24,.11,.055,0);
    g.capsule({-.25,.02},{-.37,.18+step*.45},.10,0);g.ellipse({-.38,.19+step*.45},.068,.065,3);
    g.capsule({.25,.02},{.39,.12-crouch*.06-follow},.10,0);g.ellipse({.40,.13-crouch*.06-follow},.068,.065,3);
    g.roundBox(-.27,-.045,.54,.34,.13,3);g.roundBox(-.15,.055,.30,.16,.065,2);
    g.capsule({-.075,.13},{.075,.13},.032,8);g.ellipse({.20,.025},.025,.025,6);
    g.capsule({-.17,-.43},{-.20-follow,-.57},.032,0);g.ellipse({-.20-follow,-.58},.052,.052,2);
    g.roundBox(-.37,-.46,.74,.43,.19,0);g.roundBox(-.29,-.375,.58,.27,.12,3);
    g.ellipse({-.14+look*.033,-.253},.041,.058*blink,4);g.ellipse({.14+look*.033,-.253},.041,.058*blink,4);
    if(blink>.4){g.ellipse({-.151+look*.033,-.276},.012,.014,3);g.ellipse({.129+look*.033,-.276},.012,.014,3);}
    g.capsule({-.038,-.153},{.038,-.153},.020,0);g.ellipse({-.245,-.19},.027,.017,9);g.ellipse({.245,-.19},.027,.017,9);
}
void parcel(Glyph &g) {
    g.roundBox(-.19,-.18,.38,.36,.065,2);g.roundBox(-.18,-.17,.36,.10,.04,8);
    g.roundBox(-.035,-.18,.07,.36,.025,3);g.roundBox(.055,.035,.085,.075,.022,0);
    g.capsule({.073,.073},{.092,.09},.014,3);g.capsule({.092,.09},{.122,.055},.014,3);
}
void courier(Art &art,const DevFest::Route &route,const DevFest::Sample &sample,double size) {
    const auto &visit=route.visits[sample.visit];const auto p=sample.progress;
    const double face=visit.exit.x()<visit.center.x()?-1:1;
    targetVisit(art,route,sample);
    const double open=sample.phase==DevFest::Phase::Hold?unit(1-smooth(p/.14)+smooth((p-.3)/.3)):1;
    portal(art,visit.exit,visit.exit-visit.center,size,open,0);
    if(sample.next!=sample.stop)portal(art,visit.nextEntry,route.stops[sample.next].center-visit.nextEntry,size,open*.75);
    const bool hold=sample.phase==DevFest::Phase::Hold;
    const double crouch=hold?smooth((p-.66)/.16)*(1-smooth((p-.9)/.1)):0;
    const bool airborne=sample.phase==DevFest::Phase::Departure||sample.phase==DevFest::Phase::Gap;
    QPointF point=sample.point;
    if(sample.phase==DevFest::Phase::Departure)point.ry()-=std::sin(pi*p)*size*.48;
    if(sample.phase==DevFest::Phase::Arrival)point.ry()-=std::sin(pi*p)*size*.14;
    if(sample.phase==DevFest::Phase::Gap)point.ry()-=std::sin(pi*p)*size*.25;
    const double landing=hold?artKick(p/.22):0;
    const double opacity=route.stops.size()==1&&sample.phase==DevFest::Phase::Arrival?smooth(p/.16):1;
    Glyph robot{art,point+QPointF(0,size*(.08*crouch+.08*landing)),size,airborne?face*-.16*std::sin(pi*p):face*(.04*crouch-.055*landing),face*(1+.10*crouch+.08*landing),1-.19*crouch-.14*landing,opacity};
    const double activity=hold?1-smooth(p/.12)+smooth((p-.86)/.14):1;
    courierBody(robot,sample.time,activity,crouch,hold?1-.7*std::sin(pi*p):1,airborne);
    if(hold){
        Glyph response{art,visit.center+QPointF(0,size*.49),size,0,1,.36};
        artBurst(response,std::sin(pi*unit(p/.22))*.65,0,.43);
        const double signal=smooth((p-.32)/.08)*(1-smooth((p-.62)/.10));
        for(int i=0;i<3;++i)response.ellipse({-.17+i*.17,.06-.10*std::sin(pi*unit((p-.32-i*.025)/.25))},.029,.05,i==0?1:i==1?2:6,signal);
    }
    // The parcel uses the same spatial clock slightly ahead of the robot. It
    // crosses a real gap first, rather than appearing at the next destination.
    const auto cargo=DevFest::sample(route,sample.time+.85);
    targetVisit(art,route,cargo);
    auto cargoPoint=cargo.point+QPointF(face*size*.48,size*.06);
    if(cargo.phase==DevFest::Phase::Departure||cargo.phase==DevFest::Phase::Gap)cargoPoint.ry()-=std::sin(pi*cargo.progress)*size*.6;
    const double cargoSettle=cargo.phase==DevFest::Phase::Hold?artKick(cargo.progress/.24):0;
    Glyph crate{art,cargoPoint,size,cargo.phase==DevFest::Phase::Departure?-.35*face*std::sin(pi*cargo.progress):face*.12*cargoSettle,face*(1+.12*cargoSettle),1-.12*cargoSettle,opacity};parcel(crate);
}
void relay(Art &art,const DevFest::Route &route,const DevFest::Sample &sample,double size) {
    const int count=int(route.stops.size());const auto p=sample.progress;
    const bool turning=!sample.returning&&sample.stop==count-1;
    for(int i=0;i<count;++i){
        if(count>12&&std::abs(i-sample.stop)>5)continue;
        art.targets={route.stops[i].surface};Glyph g{art,route.stops[i].center+QPointF(0,size*.1),size};
        double flip=sample.returning?(i<=sample.stop?1:0):(i<sample.stop?1:0);
        if(i==sample.stop){
            const double activation=sample.phase==DevFest::Phase::Arrival?0:sample.phase==DevFest::Phase::Hold?artSpring(p/.34):1;
            flip=sample.returning?1-activation:activation;
            if(turning&&sample.phase==DevFest::Phase::Hold)flip*=1-artSpring((p-.66)/.34);
            if(turning&&(sample.phase==DevFest::Phase::Departure||sample.phase==DevFest::Phase::Gap))flip=0;
        }
        const double receive=i==sample.stop&&sample.phase==DevFest::Phase::Hold?artKick(p/.34):0;
        g.roundBox(-.38,.29,.75,.10,.05,5);g.capsule({-.25,.29},{-.25,-.31},.055,0);g.ellipse({-.25,-.035},.068,.068,2);
        const double width=.60*std::cos(pi*flip),left=-.25+std::min(0.0,width),w=std::max(.025,std::abs(width)),top=-.31-.06*receive;
        g.roundBox(left,top,w,.49+.06*receive,.11,flip>.5?6:0);g.roundBox(left+w*.1,top+.06,w*.80,.35,.08,3);
        if(flip>.5){g.capsule({left+w*.23,top+.24},{left+w*.43,top+.32},.037,6);g.capsule({left+w*.43,top+.32},{left+w*.78,top+.14},.037,6);}
        else {
            g.roundBox(left+w*.19,top+.14,w*.19,.065,.02,1);g.roundBox(left+w*.45,top+.14,w*.34,.065,.02,5);
            g.roundBox(left+w*.19,top+.26,w*.60,.055,.02,5);
        }
        for(int dot=0;dot<3;++dot){const double wave=i==sample.stop?std::sin(pi*unit((p-dot*.055)/.4)):0;g.ellipse({-.13+dot*.16,.34-.025*wave},.022,.022,dot==0?1:dot==1?2:6);}
        if(receive>.01)artBurst(g,receive,2,.53);
    }
    targetVisit(art,route,sample);
    const bool acknowledgement=sample.returning||(turning&&(sample.phase==DevFest::Phase::Departure||sample.phase==DevFest::Phase::Gap||(sample.phase==DevFest::Phase::Hold&&p>.66)));
    const bool travelling=sample.phase==DevFest::Phase::Departure||sample.phase==DevFest::Phase::Gap;
    const double rotate=(travelling?std::sin(pi*p):0)*pi*.5;
    const double catchPulse=sample.phase==DevFest::Phase::Hold?artKick(p/.30):0;
    QPointF point=sample.point+QPointF(0,-size*.49);
    if(sample.phase==DevFest::Phase::Hold)point.ry()+=size*(.075*catchPulse-.05*std::sin(pi*p));
    Glyph packet{art,point,size*.54,rotate,1+.18*catchPulse,1-.18*catchPulse,1};
    const double morph=travelling?.55*(1-std::sin(pi*p)):.55;
    packet.softShape({0,0},.5,.5,morph,0,acknowledgement?6:0);packet.softShape({0,0},.34,.34,morph,0,3);
    if(acknowledgement){packet.capsule({-.20,0},{-.04,.16},.085,6);packet.capsule({-.04,.16},{.24,-.18},.085,6);}
    else {
        packet.capsule({-.12,-.14},{-.26,0},.065,0);packet.capsule({-.26,0},{-.12,.14},.065,0);
        packet.capsule({.12,-.14},{.26,0},.065,0);packet.capsule({.26,0},{.12,.14},.065,0);
        packet.ellipse({0,-.38},.035,.035,2);
    }
    if(sample.phase!=DevFest::Phase::Hold)for(int i=1;i<=3;++i){
        Glyph trace{art,point-sample.heading*(size*(.34+i*.15)),size,std::atan2(sample.heading.y(),sample.heading.x())};
        trace.capsule({-.035,0},{.035,0},.045,acknowledgement?6:0,.42-i*.08);
    }
}
void foldedSheet(Glyph &g,double progress) {
    g.softShape({0,0},.34,.34,.75,pi/4,3);
    g.polygon({{-.47,0},{0,0},{0,.47}},5);
    g.capsule({-.39,0},{.39,0},.013,5);g.capsule({0,-.39},{0,.39},.013,5);
    for(int fold=0;fold<3;++fold){
        const double t=artSpring((progress-fold*.27)/.24),reach=.43*std::cos(pi*t);
        if(fold==0)g.polygon({{0,-.43},{0,.43},{reach,0}},t>.5?0:3);
        if(fold==1)g.polygon({{-.43,0},{.43,0},{0,-reach}},t>.5?2:3);
        if(fold==2)g.polygon({{-.30,0},{.30,0},{reach*.6,.30}},t>.5?6:3);
    }
    g.ellipse({0,0},.038,.038,1);
}
void heronBody(Glyph &g,double wing,double flight,double time) {
    const double wingY=-.20-.44*(.5+.5*wing),nod=.018*std::sin(time*2.1),blink=artBlink(time,.35);
    const double legY=.39*(1-flight)+.15*flight;
    g.polygon({{-.07,.04},{.32,wingY*.82},{.45,wingY*.82+.07},{.18,.10}},5);
    g.polygon({{.05,-.02},{.32,wingY*.82},{.38,wingY*.82+.035}},6);
    g.capsule({-.04,.11},{-.1,legY},.028,2);g.capsule({.08,.12},{.12,legY+.01},.028,2);
    g.capsule({-.1,legY},{.035,legY+.012},.028,2);g.capsule({.12,legY+.01},{.25,legY+.015},.028,2);
    g.polygon({{-.48,.035},{-.22,-.13},{-.03,.10},{-.17,.17}},0);
    g.ellipse({-.06,.01},.29,.17,3);g.ellipse({-.10,.08},.22,.08,5);
    g.polygon({{-.08,.075},{-.60,wingY},{-.50,wingY-.065},{-.12,-.17}},3);
    g.polygon({{-.08,.075},{-.60,wingY},{-.31,wingY*.70}},0);
    g.ellipse({-.55,wingY-.015},.061,.035,3);
    g.capsule({.13,.025},{.20,-.28+nod},.105,3);g.capsule({.20,-.28+nod},{.32,-.40+nod},.10,3);
    g.capsule({.115,-.01},{.165,-.22+nod},.028,5);
    g.ellipse({.355,-.40+nod},.108,.076,3);
    g.polygon({{.435,-.425+nod},{.70,-.39+nod},{.438,-.365+nod}},2);
    g.ellipse({.388,-.417+nod},.024,.031*blink,4);
    if(blink>.4)g.ellipse({.394,-.427+nod},.008,.009,3);
    g.capsule({.29,-.45+nod},{.19,-.49+nod+.012*wing},.026,1);
}
void paperBoat(Glyph &g) {
    g.polygon({{-.51,-.01},{.51,-.01},{.28,.23},{-.27,.23}},3);
    g.polygon({{-.51,-.01},{0,.15},{-.27,.23}},0);g.polygon({{.51,-.01},{0,.15},{.28,.23}},5);
    g.polygon({{-.32,-.02},{0,-.34},{.31,-.02}},3);g.polygon({{0,-.34},{.31,-.02},{0,.07}},0);
    g.roundBox(-.49,-.035,.98,.07,.035,3);g.roundBox(.23,.06,.10,.045,.02,2);
    g.capsule({0,-.34},{0,-.43},.018,6);g.polygon({{0,-.43},{.13,-.39},{0,-.36}},1);
}
void heron(Art &art,const DevFest::Route &route,const DevFest::Sample &sample,double size) {
    targetVisit(art,route,sample);const double p=sample.progress;const bool first=sample.stop==0,last=sample.stop==route.stops.size()-1;
    const double face=sample.heading.x()<0?-1:1;
    const bool hold=sample.phase==DevFest::Phase::Hold;
    double bird=1,sheet=0,boat=0;
    if(first&&sample.phase==DevFest::Phase::Arrival){sheet=1;bird=0;}
    if(first&&hold){bird=smooth((p-.40)/.22);sheet=1-bird;}
    const double boatStart=first?.78:.55;
    if(last&&hold){boat=smooth((p-boatStart)/.2);bird*=1-boat;}
    if(last&&(sample.phase==DevFest::Phase::Departure||sample.phase==DevFest::Phase::Gap)){boat=1;bird=0;}
    double visibility=1;
    if(first&&sample.phase==DevFest::Phase::Arrival)visibility=smooth(p/.18);
    if(last&&sample.phase==DevFest::Phase::Gap)visibility=1-smooth(p/.3);
    auto point=sample.point;
    const double flight=hold?1-smooth(p/.15)+smooth((p-.81)/.19):1;
    if(!hold)point.ry()-=std::sin(pi*p)*size*(boat>.5?.04:.22);
    const double settle=hold?artKick(p/.23):0;
    point.ry()+=size*.055*settle;
    Glyph g{art,point,size,boat>.5?std::sin(sample.time*2)*.05:std::clamp(sample.heading.y()*face,-.45,.45)*.23,face*(1+.06*settle),1-.09*settle,visibility};
    if(sheet>.002){g.alpha=sheet*visibility;g.angle+=.10*artKick((p-.13)/.44);foldedSheet(g,hold?p/.62:0);g.angle-=.10*artKick((p-.13)/.44);}
    if(bird>.002){
        g.alpha=bird*visibility;
        const double flap=std::sin(sample.time*3.1)*(flight*.72+.28)+.3*artKick((p-.65)/.35);
        heronBody(g,flap,unit(flight),sample.time);
        if(hold&&!first){Glyph landing=g;landing.origin+=QPointF(0,size*.41);landing.squash=.25;artBurst(landing,std::sin(pi*unit(p/.24))*.65,2,.37);}
    }
    if(boat>.002){
        g.alpha=boat*visibility;paperBoat(g);
        for(int i=0;i<3;++i){const double w=.29+i*.13,shift=.06*std::sin(sample.time*2+i),ripple=.8+.2*std::sin(sample.time*2-i);g.capsule({-w*ripple+shift,.32+i*.085},{w*ripple+shift,.32+i*.085},.018,0,.42-i*.10);}
    }
    if(first&&hold&&p>.37&&p<.7){g.alpha=visibility;artBurst(g,std::sin(pi*unit((p-.37)/.33))*.7,2,.57);}
}
void pinball(Art &art,const DevFest::Route &route,const DevFest::Sample &sample,double size) {
    const auto &visit=route.visits[sample.visit];const double p=sample.progress;const bool last=sample.stop==route.stops.size()-1;
    const double hold=sample.phase==DevFest::Phase::Hold?p:-1;
    const double compression=hold>=0?smooth((hold-.42)/.14)*(1-smooth((hold-.71)/.12)):0;
    static const int colors[]={0,1,2,6};
    for(int i=0;i<route.stops.size();++i){
        if(route.stops.size()>10&&std::abs(i-sample.stop)>4)continue;
        art.targets={route.stops[i].surface};Glyph bumper{art,route.stops[i].center+QPointF(0,-size*.1),size};
        const double impact=i==sample.stop&&hold>=0?(1-smooth(hold/.2)):0;
        const double recoil=i==sample.stop&&hold>=0?artKick(hold/.32):0;
        const double morph=.35+.27*std::sin(sample.time*1.4+i*1.7),radius=.30+.06*impact+.025*recoil;
        bumper.softShape({0,0},radius,radius,morph,i*pi/4,colors[i%4]);
        bumper.softShape({0,0},.22+.025*recoil,.22-.025*recoil,morph,i*pi/4,3);
        bumper.ellipse({0,0},.105,.105,colors[i%4]);bumper.ellipse({-.028,-.035},.031,.022,3);
        for(int dot=0;dot<3;++dot){const double a=-pi/2+dot*2*pi/3+.08*std::sin(sample.time*1.5+i);bumper.ellipse({std::cos(a)*.27,std::sin(a)*.27},.018,.018,3);}
        artBurst(bumper,impact,colors[i%4],.36);
    }
    targetVisit(art,route,sample);
    const double face=visit.exit.x()<visit.center.x()?-1:1;
    Glyph spring{art,visit.center,size,0,face};
    spring.roundBox(.28,.45,.34,.09,.045,0);spring.roundBox(.33,.49,.24,.055,.027,5);
    const double release=hold>=0?artKick((p-.71)/.29):0;
    for(int i=0;i<3;++i){const double y=.40-i*(.066-.035*compression)-.018*release;spring.capsule({.36-.035*compression,y},{.54+.035*compression,y},.045,5);}
    spring.roundBox(.28,.17+.13*compression-.025*release,.34,.075,.037,2);
    portal(art,visit.exit,visit.exit-visit.center,size*.82,sample.phase==DevFest::Phase::Hold?unit(1-smooth(p/.14)+smooth((p-.6)/.2)):1,0);
    QPointF point=sample.point;
    double radius=size*.19,visibility=1;
    if(sample.phase==DevFest::Phase::Arrival)point+=QPointF(-face*size*.32*p,-size*(.1*p+.18*std::sin(pi*p)));
    if(hold>=0){
        const QPointF hit=visit.center+QPointF(-face*size*.32,-size*.1),bank=visit.center+QPointF(-face*size*.39,-size*.48),plunger=visit.center+QPointF(face*size*.45,size*(.0+.13*compression));
        if(p<.2)point=mix(hit,bank,smooth(p/.2));
        else if(p<.43)point=mix(bank,plunger,smooth((p-.2)/.23));
        else if(p<.72)point=plunger;
        else point=mix(plunger,visit.center,smooth((p-.72)/.28));
        if(last&&p>.72){point=mix(plunger,visit.center+QPointF(0,size*.69),smooth((p-.72)/.28));radius*=1-smooth((p-.8)/.2);}
    }
    if(sample.phase==DevFest::Phase::Departure)point.ry()-=size*.38*std::sin(pi*p);
    if(last&&(sample.phase==DevFest::Phase::Departure||sample.phase==DevFest::Phase::Gap))visibility=0;
    if(sample.stop==0&&sample.phase==DevFest::Phase::Arrival)visibility=smooth(p/.15);
    if(last){spring.capsule({-.22,.62},{.22,.62},.05,5);spring.capsule({-.15,.68},{.15,.68},.025,0,.7);}
    if(visibility>.002&&radius>.01){
        const double squash=hold>=0?.12*compression-.10*artKick(p/.22):0;
        if(sample.phase==DevFest::Phase::Departure)for(int i=1;i<=3;++i){
            const auto trail=point-sample.heading*(radius*(2+i*.75));art.ellipse(trail,radius*(.22-i*.035),radius*(.22-i*.035),i==1?2:5,(.34-i*.07)*visibility);
        }
        Glyph ball{art,point,radius*2,sample.time*1.6,1+squash,1-squash,visibility};
        ball.softShape({0,0},.50,.50,compression*.30,0,3);ball.softShape({.07,.06},.36,.35,compression*.30,0,0);
        ball.ellipse({-.15,-.18},.14,.105,3);ball.ellipse({.23,.19},.065,.065,2);
    }
}
void geckoHead(Glyph &g,double time,double look=0) {
    const double blink=artBlink(time,.65);
    g.softShape({.33,0},.205,.15,.28,0,6);g.ellipse({.46,.015},.085,.10,6);
    g.ellipse({.30,-.13},.078,.078,3);g.ellipse({.323+look*.02,-.132},.032,.048*blink,4);
    g.ellipse({.34,.12},.065,.065,3);g.ellipse({.359+look*.02,.12},.028,.039*blink,4);
    if(blink>.4){g.ellipse({.333+look*.02,-.15},.011,.013,3);g.ellipse({.368+look*.02,.105},.009,.011,3);}
    g.capsule({.425,.05},{.475,.056},.013,4);g.capsule({.475,.056},{.505,.037},.013,4);g.ellipse({.475,-.026},.010,.010,4);
}
void geckoBody(Glyph &g,double gait,double grip,double time,double curiosity) {
    QPolygonF tail;
    const double lag=.075*std::sin(time*2.3-.7)*(1-grip*.55);
    const QPointF a(-.24,.01),b(-.54,.25+lag*.3),c(-.90,-.25+lag),d(-.63,-.37+lag*.65);
    for(int i=0;i<=8;++i){const double t=i/8.0,q=1-t;tail<<a*(q*q*q)+b*(3*q*q*t)+c*(3*q*t*t)+d*(t*t*t);}
    for(int i=1;i<tail.size();++i)g.capsule(tail[i-1],tail[i],.14*(1-double(i)/tail.size())+.012,i==tail.size()-1?0:6);
    for(int leg=0;leg<4;++leg){
        const double side=leg%2?1:-1,x=leg<2?.14:-.23,step=std::sin(gait+(leg==0||leg==3?0:pi))*.075*(1-grip*.92);
        const double wave=leg==0?curiosity:0;
        const QPointF shoulder(x,side*.08),elbow(x-.10+step+.04*wave,side*(.27-.055*wave)),foot(x+.10+step+.07*wave,side*(.37-.12*wave));
        g.capsule(shoulder,elbow,.078,6);g.capsule(elbow,foot,.060,6);g.ellipse(foot,.052,.047,6);
        for(int toe=0;toe<3;++toe){const QPointF end=foot+QPointF((toe-1)*.071+.035,side*(.095-std::abs(toe-1)*.025));g.capsule(foot,end,.026,6);g.ellipse(end,.024,.020,3);}
    }
    g.ellipse({-.07,.015},.32,.16,6);g.ellipse({-.09,.066},.25,.075,7);
    g.roundBox(-.245,-.065,.105,.065,.030,0);g.ellipse({-.055,-.05},.039,.038,2);g.roundBox(.035,-.073,.080,.063,.029,1);
    geckoHead(g,time,.7+curiosity*.3);
}
void gecko(Art &art,const DevFest::Route &route,const DevFest::Sample &sample,double size) {
    const auto &visit=route.visits[sample.visit];const double p=sample.progress;
    targetVisit(art,route,sample);
    auto point=sample.point;QPointF heading=sample.heading;
    if(sample.phase==DevFest::Phase::Hold){
        const auto incoming=DevFest::direction(visit.center-visit.entry),outgoing=DevFest::direction(visit.exit-visit.center);
        const double start=std::atan2(incoming.y(),incoming.x()),turn=std::remainder(std::atan2(outgoing.y(),outgoing.x())-start,2*pi);
        const double angle=start+turn*smooth(p/.3);heading={std::cos(angle),std::sin(angle)};
        point+=QPointF(0,std::sin(p*2*pi)*size*.015);
    }
    double alpha=1;if(route.stops.size()==1&&sample.phase==DevFest::Phase::Arrival)alpha=smooth(p/.16);
    const bool hold=sample.phase==DevFest::Phase::Hold;
    const double anticipation=hold?smooth((p-.72)/.11)*(1-smooth((p-.9)/.1)):0;
    const double grip=hold?smooth(p/.12)*(1-smooth((p-.86)/.14)):0;
    // Landing transients finish in seconds, independently of panel travel and
    // dwell length. Settled poses keep their shared-clock output-pixel size.
    const double heldSeconds=hold?sample.time-visit.arriveEnd:0;
    const double settle=hold?artKick(heldSeconds/.65):0,breath=.012*std::sin(sample.time*2.7)*grip;
    Glyph g{art,point,size,std::atan2(heading.y(),heading.x()),1-.045*anticipation+.045*settle,1+.075*anticipation-.065*settle+breath,alpha};
    const double curiosity=hold?smooth((p-.32)/.12)*(1-smooth((p-.66)/.15)):0;
    geckoBody(g,sample.time*6,grip,sample.time,curiosity);
    if(hold){
        Glyph response{art,g.point({-.34,0}),size,g.angle};
        const double stamp=std::sin(pi*unit(heldSeconds/.75))*.6;
        artBurst(response,stamp,6,.41);
        if(curiosity>.002){g.capsule({.43,-.27},{.46,-.35},.023,2,curiosity);g.ellipse({.50,-.22},.022,.022,1,curiosity);}
    }
    // A brief separate eye/toe peek precedes the incoming body across a broad
    // gap. It remains clipped to the destination's real edge.
    if(sample.phase==DevFest::Phase::Gap&&visit.gapDistance>size*.7){
        const double peek=smooth((p-.42)/.19)*(1-smooth((p-.82)/.18));
        if(peek>.002){art.targets={route.stops[sample.next].surface};const auto inward=DevFest::direction(route.stops[sample.next].center-visit.nextEntry);
            Glyph head{art,visit.nextEntry-inward*(size*.25),size,std::atan2(inward.y(),inward.x()),1,1,peek};geckoHead(head,sample.time,1);
            for(int side:{-1,1})for(int toe=0;toe<3;++toe)head.capsule({.24,side*.18},{.34+toe*.035,side*(.2+toe*.04)},.027,6);
        }
    }
}
Frame devfestFrame(const Settings &settings,const QVector<Surface> &surfaces,double time) {
    Frame result;if(settings.brightness<=0||surfaces.isEmpty())return result;
    struct Cache {QVector<Surface> surfaces;int effect=0,gapSpeed=0;bool reverse=false;DevFest::Route route;};static thread_local Cache cache;
    bool same=cache.effect==settings.effect&&cache.gapSpeed==settings.gapSpeed&&cache.reverse==settings.routeReverse&&cache.surfaces.size()==surfaces.size();
    for(int i=0;same&&i<surfaces.size();++i){const auto &a=cache.surfaces[i],&b=surfaces[i];same=a.id==b.id&&a.instanceIndex==b.instanceIndex&&a.projection==b.projection&&a.boundary==b.boundary&&a.cells==b.cells&&a.mesh==b.mesh;}
    if(!same){cache.surfaces=surfaces;cache.effect=settings.effect;cache.gapSpeed=settings.gapSpeed;cache.reverse=settings.routeReverse;cache.route=DevFest::makeRoute(settings,surfaces);}
    const auto &route=cache.route;if(route.visits.isEmpty())return result;
    const auto sample=DevFest::sample(route,time);const double size=std::clamp(settings.actorSize,32,240);
    Art art{result,surfaces,artPanels(surfaces),settings,{}};
    switch(settings.effect){
        case 3:result.stage=sample.phase==DevFest::Phase::Gap?"Courier crossing":"Portal Courier";courier(art,route,sample,size);break;
        case 4:result.stage=sample.returning?"Returning acknowledgement":"Pixel Relay";relay(art,route,sample,size);break;
        case 5:result.stage=sample.stop==route.stops.size()-1&&sample.phase==DevFest::Phase::Departure?"Paper boat":"Foldwing Heron";heron(art,route,sample,size);break;
        case 6:result.stage=sample.phase==DevFest::Phase::Gap?"Portal crossing":"Pinball Portals";pinball(art,route,sample,size);break;
        case 7:result.stage=sample.phase==DevFest::Phase::Gap?"Edge peek":"Stencil Gecko";gecko(art,route,sample,size);break;
    }
    // One quiet reset beat closes the whole performance, including stationary
    // flags/portals. The scene never snaps a different prop into view at wrap.
    const double envelope=smooth(sample.time/.38)*(1-smooth((sample.time-(route.period-.38))/.38));
    if(envelope<1)for(auto &shape:result.shapes)shape.color.setAlphaF(shape.color.alphaF()*envelope);
    result.shapes.erase(std::remove_if(result.shapes.begin(),result.shapes.end(),[](const Primitive &shape){return shape.color.alpha()==0;}),result.shapes.end());
    return result;
}
}

Frame frame(const Settings &settings,const QVector<Surface> &input,double elapsed) {
    Frame out;
    if(settings.effect<1 || settings.effect>7 || input.isEmpty()) return out;
    const double time=std::isfinite(elapsed)?std::max(0.0,elapsed):0.0;
    QVector<Surface> surfaces;
    for(const auto &s:input) if(!s.id.isEmpty()) {
        auto sanitized=s;
        sanitized.aspect=std::isfinite(s.aspect)?std::clamp(s.aspect,.1,10.0):1.0;
        if(sanitized.mesh.isEmpty())QTransform::quadToQuad({{0,0},{1,0},{1,1},{0,1}},sanitized.boundary,sanitized.projection);
        surfaces.append(std::move(sanitized));
    }
    if(settings.effect<=2){
        std::sort(surfaces.begin(),surfaces.end(),[](const Surface &a,const Surface &b){return a.id==b.id?a.instanceIndex<b.instanceIndex:a.id<b.id;});
        surfaces.erase(std::unique(surfaces.begin(),surfaces.end(),[](const Surface &a,const Surface &b){return a.id==b.id&&a.instanceIndex==b.instanceIndex;}),surfaces.end());
    }else{
        // Scene has resolved ordered routeUid membership. Keep that order and
        // the transient instance address even when old files have duplicate IDs.
        QSet<QString> addresses;
        surfaces.erase(std::remove_if(surfaces.begin(),surfaces.end(),[&](const Surface &s){const auto key=s.id+QChar(0x1f)+QString::number(s.instanceIndex);if(addresses.contains(key))return true;addresses.insert(key);return false;}),surfaces.end());
    }
    // The practical mapper has small groups. Limit exceptional/malformed input
    // so route search and the minimum per-surface geometry are also bounded.
    if(surfaces.size()>128) surfaces.resize(128);
    if(surfaces.isEmpty()) return out;
    if(settings.effect>=3)return devfestFrame(settings,surfaces,time);
    const int count=int(surfaces.size());
    Builder builder{out};
    if(settings.effect==2) {
        out.stage="Focus";
        const int budget=maxShapes/count;
        for(const auto &s:surfaces) field(builder,s,settings,time,budget,1,true);
        return out;
    }
    const auto &motion=cachedMotion(surfaces,settings.seed);const auto &stops=motion.stops;
    const auto times=timeline(settings,count);
    const bool explore=time<times.exploreEnd;
    const bool overload=!explore && time<times.overloadEnd;
    const bool reboot=!explore && !overload && time<times.titleEnd;
    out.stage=explore?"Explore":overload?"Overload":reboot?"Reboot":"Ambient";
    const double ambient=time-times.titleEnd;
    const double cycle=std::max(18.0,count*3.1+5.0),visit=ambient>=0?std::fmod(ambient,cycle):0;
    const double duration=explore?times.exploreEnd:count*3.1;
    const double phaseTime=explore?time:visit;
    const double distance=travel(phaseTime/duration)*motion.total;
    const auto active=pose(motion,surfaces,settings.seed,distance);
    const int surfaceBudget=(maxShapes-90)/count;
    const auto &cells=cellLayout(surfaces,motion,settings,std::max(0,surfaceBudget-20));
    for(int i=0;i<count;++i) {
        const auto &stop=stops[i];const auto &s=surfaces[stop.index];
        const double progress=explore?(i<active.stop?1:i==active.stop?active.t:0):1;
        const double age=std::max(0.0,time-travelTime(motion.offsets[i+1],motion.total,times.exploreEnd));
        const double fade=reboot?.32+.25*(1-smooth((time-times.overloadEnd)/3.0)):1;
        int fragmentBudget=std::min(12,surfaceBudget);
        if(explore && surfaceBudget>=4) fragmentBudget-=3;
        // Reserve chromatic duplicate slots during overload.
        if(overload) fragmentBudget=fragmentBudget*4/5;
        const double rebootProgress=reboot?(time-times.overloadEnd)/(times.titleEnd-times.overloadEnd):-1;
        if(explore||(!overload&&!reboot))reactiveCells(builder,s,cells[i],settings,motion,phaseTime,duration,time,explore?1:.8);
        fragments(builder,s,stop,settings,progress,age,time,fragmentBudget,overload,fade,rebootProgress);
        if(explore && progress>0 && surfaceBudget>=4) trace(builder,s,settings,time,.2*progress);
    }
    if(explore) {
        const double progress=unit(time/duration);
        const double fade=smooth(progress/.025)*(1-smooth((progress-.975)/.025));
        snake(builder,surfaces,motion,settings,distance,fade);
    } else if(reboot) {
        const double t=(time-times.overloadEnd)/(times.titleEnd-times.overloadEnd);
        out.titleOpacity=smooth((t-.12)/.3)*(1-smooth((t-.72)/.28));
    } else if(!overload) {
        if(visit<duration) {
            const double progress=unit(visit/duration);
            const double fade=smooth(progress/.025)*(1-smooth((progress-.975)/.025));
            snake(builder,surfaces,motion,settings,distance,.8*fade);
        }
    }
    return out;
}
}
