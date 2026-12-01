#pragma once
#include "dynamic-metric.h"
#include <algorithm>
#include <cmath>
#include <limits>

// Output-pixel waypoints and an absolute-time clock shared by the five routed
// scenes. Input order is authoritative; membership is resolved by Scene.
namespace PotatoDynamic::DevFest {
inline double length(QPointF p) {return std::hypot(p.x(),p.y());}
inline double cross(QPointF a,QPointF b) {return a.x()*b.y()-a.y()*b.x();}
inline QPointF direction(QPointF p) {const double n=length(p);return n>1e-8?p/n:QPointF(1,0);}
inline double ease(double t) {t=std::clamp(t,0.0,1.0);return t*t*(3-2*t);}
inline double referencePeriod(int effect) {
    switch(effect){case 3:return 32;case 4:return 24;case 5:return 40;case 6:return 24;case 7:return 32;default:return 0;}
}
inline QPointF edgeToward(const Surface &s,QPointF center,QPointF toward) {
    const QPointF ray=direction(toward-center);
    double nearest=std::numeric_limits<double>::max();
    QPointF result=center;
    // Include every deformed boundary vertex, not only the four corners.
    const int cells=s.mesh.size()==(s.cells+1)*(s.cells+1)?std::clamp(s.cells,1,16):1;
    auto perimeter=[](double t){
        if(t<=1)return QPointF(t,0);
        if(t<=2)return QPointF(1,t-1);
        if(t<=3)return QPointF(3-t,1);
        return QPointF(0,4-t);
    };
    for(int i=0;i<4*cells;++i){
        const auto a=mappedPoint(s,perimeter(double(i)/cells));
        const auto b=mappedPoint(s,perimeter(double(i+1)/cells));
        const auto edge=b-a;const double determinant=cross(ray,edge);
        if(std::abs(determinant)<1e-9)continue;
        const double along=cross(a-center,edge)/determinant;
        const double fraction=cross(a-center,ray)/determinant;
        if(along>=0&&along<nearest&&fraction>=-1e-9&&fraction<=1+1e-9){nearest=along;result=center+ray*along;}
    }
    return result;
}
struct Stop {int surface=0;QPointF center;};
struct Visit {
    int stop=0,next=0;
    bool returning=false;
    QPointF entry,center,exit,nextEntry;
    double begin=0,arriveEnd=0,holdEnd=0,depart=0,end=0,gapDistance=0;
};
struct Route {
    QVector<Stop> stops;
    QVector<Visit> visits;
    double period=0;
};
inline Route makeRoute(const Settings &settings,const QVector<Surface> &surfaces) {
    Route result;const int count=std::min(128,int(surfaces.size()));
    if(count==0||referencePeriod(settings.effect)==0)return result;
    for(int i=0;i<count;++i){const int index=settings.routeReverse?count-1-i:i;result.stops<<Stop{index,mappedPoint(surfaces[index],{.5,.5})};}
    QVector<int> sequence;for(int i=0;i<count;++i)sequence<<i;
    if(settings.effect==4)for(int i=count-2;i>=0;--i)sequence<<i;
    const double dwell=std::max(.6,referencePeriod(settings.effect)/sequence.size()-2.4);
    const double speed=settings.effect==5?180:settings.effect==6?240:settings.effect==7?135:160;
    for(int i=0;i<sequence.size();++i){
        const int stop=sequence[i],previous=sequence[(i+sequence.size()-1)%sequence.size()],next=sequence[(i+1)%sequence.size()];
        const auto &current=result.stops[stop];const auto &surface=surfaces[current.surface];
        QPointF incoming=result.stops[previous].center,outgoing=result.stops[next].center;
        if(previous==stop)incoming=current.center-(outgoing-current.center);
        if(next==stop)outgoing=current.center-(incoming-current.center);
        if(count==1){incoming=current.center+QPointF(-1,0);outgoing=current.center+QPointF(1,0);}
        Visit visit;visit.stop=stop;visit.next=next;visit.returning=settings.effect==4&&i>=count;
        visit.center=current.center;visit.entry=edgeToward(surface,current.center,incoming);visit.exit=edgeToward(surface,current.center,outgoing);
        visit.begin=result.period;
        visit.arriveEnd=visit.begin+std::max(.15,length(visit.center-visit.entry)/speed);
        visit.holdEnd=visit.arriveEnd+dwell;
        visit.depart=visit.holdEnd+std::max(.15,length(visit.exit-visit.center)/speed);
        const auto &nextStop=result.stops[next];
        visit.nextEntry=edgeToward(surfaces[nextStop.surface],nextStop.center,current.center);
        visit.gapDistance=next==stop?0:length(visit.nextEntry-visit.exit);
        visit.end=visit.depart+visit.gapDistance/(300*std::clamp(settings.gapSpeed,25,300)/100.0);
        result.period=visit.end;result.visits<<visit;
    }
    return result;
}
enum class Phase {Arrival,Hold,Departure,Gap};
struct Sample {
    int visit=0,stop=0,next=0;
    Phase phase=Phase::Arrival;
    double progress=0,time=0;
    bool returning=false;
    QPointF point,heading{1,0};
};
inline Sample sample(const Route &route,double elapsed) {
    Sample result;if(route.visits.isEmpty()||route.period<=0)return result;
    result.time=std::fmod(std::isfinite(elapsed)?std::max(0.0,elapsed):0.0,route.period);
    auto found=std::upper_bound(route.visits.cbegin(),route.visits.cend(),result.time,[](double time,const Visit &visit){return time<visit.end;});
    result.visit=std::clamp(int(found-route.visits.cbegin()),0,int(route.visits.size())-1);
    const auto &visit=route.visits[result.visit];result.stop=visit.stop;result.next=visit.next;result.returning=visit.returning;
    QPointF start,end;
    if(result.time<visit.arriveEnd){
        result.phase=Phase::Arrival;result.progress=(result.time-visit.begin)/(visit.arriveEnd-visit.begin);start=visit.entry;end=visit.center;
    }else if(result.time<visit.holdEnd){
        result.phase=Phase::Hold;result.progress=(result.time-visit.arriveEnd)/(visit.holdEnd-visit.arriveEnd);start=end=visit.center;
    }else if(result.time<visit.depart){
        result.phase=Phase::Departure;result.progress=(result.time-visit.holdEnd)/(visit.depart-visit.holdEnd);start=visit.center;end=visit.exit;
    }else{
        result.phase=Phase::Gap;result.progress=(result.time-visit.depart)/std::max(1e-9,visit.end-visit.depart);start=visit.exit;end=visit.nextEntry;
    }
    result.progress=std::clamp(result.progress,0.0,1.0);
    result.point=start+(end-start)*(result.phase==Phase::Gap?result.progress:ease(result.progress));
    result.heading=direction(result.phase==Phase::Hold?visit.exit-visit.center:end-start);
    return result;
}
}
