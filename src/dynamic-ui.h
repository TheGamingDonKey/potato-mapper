#pragma once
#include "model.h"
#include "ui.h"
#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QListWidget>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTimer>
#include <QLineF>

class DynamicPanel : public InspectorSection {
public:
    explicit DynamicPanel(Scene *s,QWidget *parent=nullptr):InspectorSection("Dynamic FX",parent),scene(s){
        heading->setChecked(false);
        auto *description=new QLabel("One coordinated effect across the surfaces you choose.");description->setWordWrap(true);content->addWidget(description);
        auto *form=new QFormLayout;controlsForm=form;
        effect=new QComboBox;effect->setObjectName("dynamicEffect");effect->addItems({"Off","Hot-Ass Potato","Potato Focus"});for(const auto &entry:devfestEntries)if(entry.routed)effect->addItem(QString::fromUtf8(entry.name));form->addRow("Effect",effect);
        auto spin=[form](const QString &name,const QString &id,int low,int high){auto *w=new QSpinBox;w->setObjectName(id);w->setRange(low,high);form->addRow(name,w);return w;};
        speed=spin("Speed","dynamicSpeed",10,300);speed->setSuffix(" %");density=spin("Shapes","dynamicDensity",8,80);glitch=spin("Glitch","dynamicGlitch",0,100);glitch->setSuffix(" %");
        snakeWidth=spin("Snake width","dynamicSnakeWidth",8,96);snakeWidth->setSuffix(" px");
        cellSize=spin("Cell size","dynamicCellSize",24,160);cellSize->setSuffix(" px");
        cellSize->setToolTip("Size in projector-output pixels. Spacing is 1.8 times this size; Shapes limits visible cells.");
        actorSize=spin("Character size","dynamicActorSize",32,240);actorSize->setSuffix(" px");
        brightness=spin("Route brightness","dynamicBrightness",0,100);brightness->setSuffix(" %");
        gapSpeed=spin("Gap crossing speed","dynamicGapSpeed",25,300);gapSpeed->setSuffix(" %");
        reverse=new QCheckBox("Reverse route");reverse->setObjectName("dynamicReverse");form->addRow(reverse);
        palette=new QComboBox;palette->setObjectName("dynamicPalette");palette->addItems({"Holographic","White","Cyan","Violet","Amber","Mint"});form->addRow("Colour",palette);
        pause=new QCheckBox("Pause performance");pause->setObjectName("dynamicPause");form->addRow(pause);content->addLayout(form);
        members=new QListWidget;members->setObjectName("dynamicMembers");members->setMaximumHeight(115);content->addWidget(members);
        auto *all=new QPushButton("Use all visible surfaces");all->setObjectName("dynamicAllVisible");content->addWidget(all);
        routeButtons=new QWidget;auto *order=new QHBoxLayout(routeButtons);order->setContentsMargins(0,0,0,0);
        auto *up=new QPushButton("Up");up->setObjectName("routeMoveUp");auto *down=new QPushButton("Down");down->setObjectName("routeMoveDown");auto *nearest=new QPushButton("Auto-nearest");nearest->setObjectName("routeAutoNearest");
        order->addWidget(up);order->addWidget(down);order->addWidget(nearest);content->addWidget(routeButtons);
        auto *buttons=new QHBoxLayout;auto *replay=new QPushButton("Replay intro");replay->setObjectName("dynamicReplay");auto *ambient=new QPushButton("Skip to ambient");ambient->setObjectName("dynamicAmbient");buttons->addWidget(replay);buttons->addWidget(ambient);content->addLayout(buttons);
        stage=new QLabel;stage->setObjectName("dynamicStage");stage->setWordWrap(true);stage->setStyleSheet("color:#a4d6e9;font-size:11px;");content->addWidget(stage);
        auto update=[this]{if(refreshing)return;auto settings=scene->dynamic;settings.effect=effect->currentIndex();settings.speed=speed->value();settings.density=density->value();settings.palette=palette->currentIndex();settings.glitch=glitch->value();settings.snakeWidth=snakeWidth->value();settings.cellSize=cellSize->value();settings.playing=!pause->isChecked();settings.actorSize=actorSize->value();settings.brightness=brightness->value();settings.gapSpeed=gapSpeed->value();settings.routeReverse=reverse->isChecked();
            const bool event=isDevfestRoute(settings.effect);if(event!=isDevfestRoute(scene->dynamic.effect))settings.members.clear();
            if(settings.effect&&settings.members.isEmpty()&&settings.effect!=scene->dynamic.effect){if(event){if(auto *s=scene->current())settings.members<<s->routeUid;}else for(const auto &surface:scene->surfaces)if(surface.visible)settings.members<<surface.id;}
            scene->setDynamic(settings);
        };
        connect(effect,&QComboBox::currentIndexChanged,this,[update](int){update();});connect(palette,&QComboBox::currentIndexChanged,this,[update](int){update();});
        for(auto *w:{speed,density,glitch,snakeWidth,cellSize,actorSize,brightness,gapSpeed})connect(w,&QSpinBox::valueChanged,this,[update](int){update();});connect(pause,&QCheckBox::toggled,this,[update](bool){update();});connect(reverse,&QCheckBox::toggled,this,[update](bool){update();});
        connect(members,&QListWidget::itemChanged,this,[this](QListWidgetItem *){if(refreshing)return;auto settings=scene->dynamic;settings.members.clear();for(int i=0;i<members->count();++i)if(members->item(i)->checkState()==Qt::Checked)settings.members<<members->item(i)->data(Qt::UserRole).toString();scene->setDynamic(settings);});
        connect(all,&QPushButton::clicked,this,[this]{auto settings=scene->dynamic;if(!isDevfestRoute(settings.effect))settings.members.clear();for(const auto &surface:scene->surfaces){const auto id=isDevfestRoute(settings.effect)?surface.routeUid:surface.id;if(surface.visible&&!settings.members.contains(id))settings.members<<id;}scene->setDynamic(settings);});
        connect(up,&QPushButton::clicked,this,[this]{moveMember(-1);});connect(down,&QPushButton::clicked,this,[this]{moveMember(1);});
        connect(nearest,&QPushButton::clicked,this,[this]{auto settings=scene->dynamic;if(!isDevfestRoute(settings.effect)||settings.members.size()<2)return;
            auto center=[this](const QString &id){for(const auto &s:scene->surfaces)if(s.routeUid==id){const auto p=s.transform().map(s.sample(.5,.5));return QPointF(p.x()*scene->outputSize.width(),p.y()*scene->outputSize.height());}return QPointF();};
            QStringList remaining=settings.members,sorted;sorted<<remaining.takeFirst();while(!remaining.isEmpty()){const auto origin=center(sorted.last());auto best=std::min_element(remaining.begin(),remaining.end(),[&](const auto &a,const auto &b){return QLineF(origin,center(a)).length()<QLineF(origin,center(b)).length();});sorted<<*best;remaining.erase(best);}settings.members=sorted;scene->setDynamic(settings);});
        connect(replay,&QPushButton::clicked,this,[this]{scene->setDynamicTime(0);});connect(ambient,&QPushButton::clicked,this,[this]{scene->setDynamicTime(PotatoDynamic::ambientStart(scene->dynamic,int(scene->dynamicSurfaces.size())));});
        connect(scene,&Scene::structureChanged,this,[this]{refresh();});
        auto *timer=new QTimer(this);connect(timer,&QTimer::timeout,this,[this]{stage->setText(scene->dynamic.effect?QString("%1 · %2 surfaces%3").arg(scene->dynamicFrame.stage).arg(scene->dynamicSurfaces.size()).arg(scene->dynamic.playing?QString():QString(" · paused")):QString("Choose an effect to connect your surfaces. Original content returns when this is Off."));});timer->start(250);refresh();
    }
private:
    Scene *scene;bool refreshing=false;QComboBox *effect,*palette;QSpinBox *speed,*density,*glitch,*snakeWidth,*cellSize,*actorSize,*brightness,*gapSpeed;QCheckBox *pause,*reverse;QListWidget *members;QLabel *stage;QWidget *routeButtons;QFormLayout *controlsForm;
    void moveMember(int delta){const int row=members->currentRow(),next=row+delta;if(row<0||next<0||next>=members->count())return;const QSignalBlocker blocked(members);auto *item=members->takeItem(row);const auto uid=item->data(Qt::UserRole).toString();members->insertItem(next,item);auto settings=scene->dynamic;settings.members.clear();for(int i=0;i<members->count();++i)if(members->item(i)->checkState()==Qt::Checked)settings.members<<members->item(i)->data(Qt::UserRole).toString();scene->setDynamic(settings);for(int i=0;i<members->count();++i)if(members->item(i)->data(Qt::UserRole).toString()==uid)members->setCurrentRow(i);}
    void refresh(){
        refreshing=true;effect->setCurrentIndex(scene->dynamic.effect);speed->setValue(scene->dynamic.speed);density->setValue(scene->dynamic.density);glitch->setValue(scene->dynamic.glitch);palette->setCurrentIndex(scene->dynamic.palette);pause->setChecked(!scene->dynamic.playing);
        snakeWidth->setValue(scene->dynamic.snakeWidth);cellSize->setValue(scene->dynamic.cellSize);
        const bool event=isDevfestRoute(scene->dynamic.effect);actorSize->setValue(scene->dynamic.actorSize);brightness->setValue(scene->dynamic.brightness);gapSpeed->setValue(scene->dynamic.gapSpeed);reverse->setChecked(scene->dynamic.routeReverse);actorSize->setEnabled(event);brightness->setEnabled(event);gapSpeed->setEnabled(event);reverse->setEnabled(event);routeButtons->setVisible(event);
        const auto selected=members->currentItem()?members->currentItem()->data(Qt::UserRole).toString():QString();members->clear();QStringList order=event?scene->dynamic.members:QStringList();for(const auto &s:scene->surfaces){const auto id=event?s.routeUid:s.id;if(!order.contains(id))order<<id;}
        for(const auto &id:order)for(const auto &s:scene->surfaces)if((event?s.routeUid:s.id)==id){auto *item=new QListWidgetItem(s.name+(s.visible?QString():QString(" · hidden")),members);item->setData(Qt::UserRole,id);item->setFlags(item->flags()|Qt::ItemIsUserCheckable);item->setCheckState(scene->dynamic.members.contains(id)?Qt::Checked:Qt::Unchecked);if(id==selected)members->setCurrentItem(item);}
        findChild<QPushButton*>("dynamicReplay")->setText(event?"Restart route":"Replay intro");findChild<QPushButton*>("dynamicAmbient")->setVisible(!event);
        for(auto *widget:{actorSize,brightness,gapSpeed})controlsForm->setRowVisible(widget,event);controlsForm->setRowVisible(reverse,event);
        for(auto *widget:{density,glitch,snakeWidth,cellSize})controlsForm->setRowVisible(widget,!event);
        findChild<QPushButton*>("dynamicAllVisible")->setText(event?"Add visible panels":"Use all visible surfaces");
        const bool active=scene->dynamic.effect;speed->setEnabled(active);density->setEnabled(active);palette->setEnabled(active);pause->setEnabled(active);glitch->setEnabled(scene->dynamic.effect==1);snakeWidth->setEnabled(scene->dynamic.effect==1);cellSize->setEnabled(scene->dynamic.effect==1);refreshing=false;
    }
};
