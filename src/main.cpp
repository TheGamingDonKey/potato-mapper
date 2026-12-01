#include "model.h"
#include "canvas.h"
#include "branding.h"
#include "updates.h"
#include "ui.h"
#include "appearance.h"
#include "ambient-controls.h"
#include "style.h"
#include "material.h"
#include "material-menu.h"
#include "studio-widgets.h"
#include "distribution.h"
#include "../tests/appearance-theme-check.h"
#include "../tests/ambient-glass-check.h"
#include "../tests/studio-themes-check.h"
#include "../tests/seasonal-check.h"
#include "../tests/christmas-check.h"
#include "../tests/cutout-check.h"
#include "../tests/devfest-check.h"
#include "../tests/connections-check.h"
#include "../tests/studio-check.h"
#include "../tests/material-ui-check.h"
#include "dynamic-ui.h"
#include "projects.h"
#include "project-recovery.h"
#include "launcher-refresh.h"
#include "entrance.h"
#include "../tests/appearance-check.h"
#include "../tests/fx-check.h"
#include "../tests/harvest-check.h"
#include "../tests/fall-check.h"
#include "../tests/fx-profile.h"
#include "../tests/dynamic-check.h"
#include "../tests/entrance-check.h"
#include <QMenuBar>
#include <QMenu>
#include <QDialog>
#include <QDialogButtonBox>
#include <QToolButton>
#include <QWidgetAction>
#include <QInputDialog>
#include <QProgressBar>
#include <QProcess>
#include <QLockFile>
#include <QDir>
#include <QContextMenuEvent>
#include <QApplication>
#include <QMainWindow>
#include <QToolBar>
#include <QLabel>
#include <QListWidget>
#include <QSplitter>
#include <QScrollArea>
#include <QScrollBar>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QPushButton>
#include <QComboBox>
#include <QSpinBox>
#include <QCheckBox>
#include <QSlider>
#include <QFileDialog>
#include <QMessageBox>
#include <QStatusBar>
#include <QStyle>
#include <QScreen>
#include <QWindow>
#include <QCloseEvent>
#include <QResizeEvent>
#include <QShortcut>
#include <QSignalBlocker>
#include <QTimer>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QJsonDocument>
#include <QSurfaceFormat>
#include "desktop-glass.h"
#include <QFile>
#include <QTextStream>
#include <QDesktopServices>
#include <QPointer>
#include <QSet>
#include <QSettings>
#include <QIcon>
#include <QActionGroup>
#include <QLineEdit>
#include <functional>
#include <memory>

class MainWindow : public QMainWindow {
    friend int main(int,char**);
public:
    Scene scene{this};
    Canvas *canvas,*output;
    bool smoke=false;
    explicit MainWindow(){
        setWindowTitle("Potato Mapper");setMinimumSize(760,540);
        const auto desktop=screen()->availableGeometry().size();resize(qMin(1280,desktop.width()-48),qMin(800,desktop.height()-48));
        canvas=new Canvas(&scene,true);canvas->setObjectName("editorCanvas");output=new Canvas(&scene,false);
        connect(qApp,&QCoreApplication::aboutToQuit,this,[this]{output->hide();hide();});
        output->setWindowTitle("Potato Mapper — Projector");output->setWindowFlag(Qt::FramelessWindowHint);
        output->installEventFilter(this);
        auto *bar=addToolBar("Project");bar->setObjectName("projectToolbar");bar->setMovable(false);bar->setFloatable(false);
        auto *brandIcon=new QLabel;brandIcon->setPixmap(QPixmap(":/assets/potato-mapper.png").scaled(42,42,Qt::KeepAspectRatio,Qt::SmoothTransformation));bar->addWidget(brandIcon);
        auto *brandName=new QLabel("Potato Mapper");brandName->setObjectName("brandName");brandName->setStyleSheet("font-size:16px;font-weight:700;color:#f6d396;padding-right:12px;");bar->addWidget(brandName);
        auto action=[this,bar](const QString &name,const QKeySequence &key,std::function<void()> fn){auto *a=bar->addAction(name);if(!key.isEmpty())a->setShortcut(key);connect(a,&QAction::triggered,this,fn);return a;};
        action("New",QKeySequence::New,[this]{if(!canDiscard())return;scene.newProject();refresh();});
        action("Open",QKeySequence::Open,[this]{open();});action("Save",QKeySequence::Save,[this]{save(false);});
        action("Save as",QKeySequence("Ctrl+Shift+S"),[this]{save(true);});bar->addSeparator();
        action("Undo",QKeySequence::Undo,[this]{scene.undo();});action("Redo",QKeySequence::Redo,[this]{scene.redo();});bar->addSeparator();
        action("+ Surface",QKeySequence("Ctrl+N, S"),[this]{scene.add();});action("Load media",QKeySequence("Ctrl+I"),[this]{loadMedia();});
        auto *fxAction=action("Potato FX",{},[this]{showSidebarSection(fxSection);});fxAction->setObjectName("openPotatoFx");
        auto *collections=new QMenu(this);auto *eventMenu=collections->addMenu("DevFest 2026");eventMenu->setObjectName("devfestMenu");
        for(const auto &entry:devfestEntries){if(entry.id==28)eventMenu->addSeparator();auto *a=eventMenu->addAction(QString::fromUtf8(entry.name));a->setObjectName(QString(entry.routed?"devfestRoute%1":"devfestPattern%1").arg(entry.id));a->setToolTip(QString::fromUtf8(entry.description));connect(a,&QAction::triggered,this,[this,key=devfestCatalogKey(entry)]{chooseAnimation(key);});}
        collections->addSeparator();collections->addAction("Browse all animations…",this,[this]{showAnimationBrowser();});
        if(auto *fxButton=qobject_cast<QToolButton*>(bar->widgetForAction(fxAction))){fxButton->setMenu(collections);fxButton->setPopupMode(QToolButton::MenuButtonPopup);}
        action("Dynamic FX",{},[this]{showDynamicControls();});
        addToolBarBreak();
        auto *outputBar=addToolBar("Projector output");outputBar->setObjectName("outputToolbar");outputBar->setMovable(false);outputBar->setFloatable(false);
        auto *outputPanel=new QWidget;outputPanel->setObjectName("outputPanel");auto *outputLayout=new QVBoxLayout(outputPanel);outputLayout->setContentsMargins(4,2,4,2);outputLayout->setSpacing(5);
        auto *outputRow=new QHBoxLayout;outputRow->setSpacing(8);
        outputRow->addWidget(new QLabel("PROJECTOR OUTPUT"));
        displays=new QComboBox;displays->setObjectName("outputDisplays");displays->setMinimumWidth(160);displays->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);outputRow->addWidget(displays,1);
        auto *refreshButton=new QPushButton("Refresh");refreshButton->setObjectName("outputRefresh");outputRow->addWidget(refreshButton);
        auto *settingsButton=new QPushButton("Display settings");settingsButton->setObjectName("outputSettings");outputRow->addWidget(settingsButton);
        outputLayout->addLayout(outputRow);
        auto *outputControls=new QHBoxLayout;outputControls->setSpacing(8);
        startOutputButton=new QPushButton("Start output");startOutputButton->setObjectName("outputStart");outputControls->addWidget(startOutputButton);
        stopOutputButton=new QPushButton("Stop");stopOutputButton->setObjectName("outputStop");outputControls->addWidget(stopOutputButton);
        blackoutButton=new QPushButton("Blackout  [B]");blackoutButton->setObjectName("blackoutButton");blackoutButton->setCheckable(true);outputControls->addWidget(blackoutButton);
        outputInfo=new QLabel;outputInfo->setObjectName("outputStatus");outputInfo->setMinimumWidth(0);outputInfo->setWordWrap(true);outputInfo->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);outputControls->addWidget(outputInfo,1);
        outputLayout->addLayout(outputControls);outputBar->addWidget(outputPanel);outputPanel->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Preferred);
        auto *entranceControls=new QHBoxLayout;entranceControls->setSpacing(8);
        auto *scanLabel=new QLabel("POTATO SCAN");scanLabel->setObjectName("potatoScanLabel");scanLabel->setStyleSheet("color:#91d6d8;font-size:11px;font-weight:600;");entranceControls->addWidget(scanLabel);
        entrancePlay=new QPushButton("Play entrance");entrancePlay->setObjectName("entrancePlay");entrancePlay->setToolTip("Turn off blackout and trace your mapped surfaces, build a scan grid, then reveal their content.");entranceControls->addWidget(entrancePlay);
        entranceSkip=new QPushButton("Skip");entranceSkip->setObjectName("entranceSkip");entranceControls->addWidget(entranceSkip);
        entranceAutomatic=new QCheckBox("On output start");entranceAutomatic->setObjectName("entranceAutomatic");entranceAutomatic->setChecked(QSettings().value("output/entrance",true).toBool());entranceControls->addWidget(entranceAutomatic);
        entranceInfo=new QLabel("8-second mapping reveal");entranceInfo->setObjectName("entranceInfo");entranceInfo->setStyleSheet("color:#9caab6;font-size:11px;");entranceControls->addWidget(entranceInfo,1);outputLayout->addLayout(entranceControls);
        connect(entrancePlay,&QPushButton::clicked,this,[this]{scene.playEntrance();updateOutputStatus();});
        connect(entranceSkip,&QPushButton::clicked,this,[this]{scene.skipEntrance();});
        connect(entranceAutomatic,&QCheckBox::toggled,this,[this](bool enabled){if(!smoke)QSettings().setValue("output/entrance",enabled);});
        connect(&scene,&Scene::changed,this,[this]{updateEntranceStatus();});
        connect(refreshButton,&QPushButton::clicked,this,[this]{updateDisplays();});
        connect(startOutputButton,&QPushButton::clicked,this,[this]{showOutput();});
        connect(stopOutputButton,&QPushButton::clicked,this,[this]{output->hide();updateOutputStatus();});
        connect(blackoutButton,&QPushButton::toggled,this,[this](bool v){scene.blackout=v;emit scene.changed();updateOutputStatus();});
        connect(settingsButton,&QPushButton::clicked,this,[]{QDesktopServices::openUrl(QUrl("ms-settings:display"));});
        connect(displays,&QComboBox::currentIndexChanged,this,[this]{selectedDisplay=displays->currentData().toString();if(!smoke&&!selectedDisplay.isEmpty())QSettings().setValue("output/display",selectedDisplay);updateOutputStatus();});
        auto *blackShortcut=new QShortcut(QKeySequence("B"),this);connect(blackShortcut,&QShortcut::activated,blackoutButton,&QPushButton::click);
        auto *outBlack=new QShortcut(QKeySequence("B"),output);connect(outBlack,&QShortcut::activated,blackoutButton,&QPushButton::click);
        selectedDisplay=QSettings().value("output/display").toString();
        auto *split=new QSplitter;split->setObjectName("editorSplitter");split->setHandleWidth(6);split->setChildrenCollapsible(false);setCentralWidget(split);
        auto *panel=new QWidget;panel->setObjectName("surfaceSidebar");panel->setMinimumWidth(260);panel->setMaximumWidth(600);
        auto *layout=new QVBoxLayout(panel);layout->setContentsMargins(12,12,8,12);layout->setSpacing(8);
        auto *surfaceHeading=new QLabel("SURFACES");surfaceHeading->setObjectName("surfaceHeading");surfaceHeading->setStyleSheet("font-weight:600;color:#90a8b5;");layout->addWidget(surfaceHeading);
        list=new QListWidget;list->setObjectName("surfaceList");list->setContextMenuPolicy(Qt::CustomContextMenu);list->setToolTip("Right-click a surface for media actions. Double-click to rename.");
        list->setTextElideMode(Qt::ElideMiddle);list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);list->setMinimumHeight(100);list->setMaximumHeight(190);layout->addWidget(list,1);
        connect(list,&QListWidget::currentRowChanged,this,[this](int row){scene.select(row);});
        connect(list,&QListWidget::customContextMenuRequested,this,[this](const QPoint &pos){const auto *item=list->itemAt(pos);if(item)surfaceMenu(list->row(item),list->viewport()->mapToGlobal(pos));});
        connect(list,&QListWidget::itemDoubleClicked,this,[this]{renameSelected();});
        connect(canvas,&Canvas::surfaceContextMenuRequested,this,[this](int index,const QPoint &pos){surfaceMenu(index,pos);});
        connect(canvas,&Canvas::animationRequested,this,[this](int key){chooseAnimation(key);});
        auto *surfaceButtons=new QHBoxLayout;
        auto button=[this](const QString &text,std::function<void()> fn){auto *b=new QPushButton(text);connect(b,&QPushButton::clicked,this,fn);return b;};
        surfaceButtons->addWidget(button("Duplicate",[this]{if(auto *s=scene.current()){scene.checkpoint();Surface copy=*s;copy.id=QUuid::createUuid().toString(QUuid::WithoutBraces);copy.name+=" copy";for(auto &p:copy.corners)p+=QPointF(.025,.025);scene.surfaces.append(copy);scene.selected=int(scene.surfaces.size())-1;scene.touch(true);}}));
        surfaceButtons->addWidget(button("Delete",[this]{deleteSelectedSurface();}));
        auto *orderButtons=surfaceButtons;
        orderButtons->addWidget(button("Back",[this]{int i=scene.selected;if(i>0){scene.checkpoint();scene.surfaces.swapItemsAt(i,i-1);scene.selected--;scene.touch(true);}}));
        orderButtons->addWidget(button("Forward",[this]{int i=scene.selected;if(i>=0&&i+1<scene.surfaces.size()){scene.checkpoint();scene.surfaces.swapItemsAt(i,i+1);scene.selected++;scene.touch(true);}}));
        const QStringList surfaceButtonNames{"duplicateSurfaceButton","deleteSurfaceButton","layerBackButton","layerForwardButton"};
        for(int i=0;i<surfaceButtons->count();++i){auto *b=surfaceButtons->itemAt(i)->widget();b->setProperty("compactSurface",true);b->setObjectName(surfaceButtonNames.at(i));}layout->addLayout(surfaceButtons);
        visible=new QCheckBox("Visible");visible->setObjectName("surfaceVisible");locked=new QCheckBox("Lock position");locked->setObjectName("surfaceLocked");auto *flags=new QHBoxLayout;flags->addWidget(visible);flags->addWidget(locked);layout->addLayout(flags);
        connect(visible,&QCheckBox::toggled,this,[this](bool v){if(auto *s=scene.current()){scene.checkpoint();s->visible=v;scene.touch(true);}});
        connect(locked,&QCheckBox::toggled,this,[this](bool v){if(auto *s=scene.current()){scene.checkpoint();s->locked=v;scene.touch(true);}});
        auto *details=new QWidget;details->setObjectName("sidebarDetails");auto *detailLayout=new QVBoxLayout(details);detailLayout->setContentsMargins(0,0,6,0);detailLayout->setSpacing(10);
        mediaSection=new InspectorSection("Media");mediaSection->setObjectName("mediaSection");detailLayout->addWidget(mediaSection);auto *mediaLayout=mediaSection->content;
        mediaLabel=new ElidedLabel;mediaLabel->setStyleSheet("color:#b9c5cd;");mediaLayout->addWidget(mediaLabel);
        auto *mediaActions=new QHBoxLayout;
        mediaActions->addWidget(button("Load media…",[this]{loadMedia();}));
        clearButton=button("Clear media",[this]{scene.clearMedia(scene.selected);});clearButton->setObjectName("clearMediaButton");clearButton->setToolTip("Return this surface to the white grid. Keeps your mesh and original file. Undo restores the content.");mediaActions->addWidget(clearButton);mediaLayout->addLayout(mediaActions);
        videoControls=new QWidget;videoControls->setObjectName("videoControls");auto *videoLayout=new QVBoxLayout(videoControls);videoLayout->setContentsMargins(0,0,0,0);videoLayout->setSpacing(8);mediaLayout->addWidget(videoControls);
        auto *playButtons=new QHBoxLayout;
        playButton=button("Play / pause",[this]{if(auto *m=selectedMedia();m&&m->player){if(m->player->playbackState()==QMediaPlayer::PlayingState)m->player->pause();else m->player->play();}});playButtons->addWidget(playButton);
        restartButton=button("Restart",[this]{if(auto *m=selectedMedia();m&&m->player){m->player->setPosition(0);m->player->play();}});playButtons->addWidget(restartButton);videoLayout->addLayout(playButtons);
        seek=new QSlider(Qt::Horizontal);seek->setRange(0,1000);videoLayout->addWidget(seek);
        connect(seek,&QSlider::sliderReleased,this,[this]{if(auto *m=selectedMedia();m&&m->player)m->player->setPosition(m->player->duration()*seek->value()/1000);});
        mute=new QCheckBox("Mute audio");mute->setChecked(true);videoLayout->addWidget(mute);
        connect(mute,&QCheckBox::toggled,this,[this](bool v){if(auto *m=selectedMedia();m&&m->audio)m->audio->setMuted(v);});
        auto *appearance=new InspectorSection("Appearance");appearance->setObjectName("appearanceSection");detailLayout->addWidget(appearance);
        auto appearanceControl=[this,appearance](const QString &name,QSlider *&slider,QLabel *&value){
            auto *row=new QHBoxLayout;auto *label=new QLabel(name);label->setMinimumWidth(64);row->addWidget(label);
            slider=new QSlider(Qt::Horizontal);slider->setMinimumWidth(60);slider->setObjectName(name.toLower()+"Slider");slider->setRange(0,100);slider->setValue(100);slider->setAccessibleName(name);row->addWidget(slider,1);
            value=new QLabel("100 %");value->setMinimumWidth(42);value->setAlignment(Qt::AlignRight);row->addWidget(value);appearance->content->addLayout(row);
            const bool dim=name=="Brightness";
            connect(slider,&QSlider::sliderPressed,this,[slider]{slider->setProperty("appearanceEdit",false);});
            connect(slider,&QSlider::valueChanged,this,[this,slider,dim](int v){if(auto *s=scene.current()){
                const bool checkpoint=!slider->isSliderDown()||!slider->property("appearanceEdit").toBool();
                scene.setAppearance(scene.selected,dim?v:s->brightness,dim?s->opacity:v,checkpoint);slider->setProperty("appearanceEdit",true);
            }});
        };
        appearanceControl("Brightness",brightness,brightnessValue);appearanceControl("Opacity",opacity,opacityValue);
        brightness->setToolTip("Dim this surface. 100% keeps its original brightness.");opacity->setToolTip("Fade this surface to reveal layers underneath. 0% is transparent.");
        auto *blendForm=new QFormLayout;blendPicker=new QComboBox;blendPicker->setObjectName("blendPicker");blendPicker->addItems({"Normal","Screen","Add"});blendForm->addRow("Blend",blendPicker);appearance->content->addLayout(blendForm);
        blendPicker->setToolTip("Normal covers lower layers. Screen and Add keep black transparent over other surfaces; Add can reach white more quickly.");
        connect(blendPicker,&QComboBox::currentIndexChanged,this,[this](int index){scene.setBlend(scene.selected,index);});
        resetAppearance=button("Reset appearance",[this]{scene.resetAppearance(scene.selected);});resetAppearance->setObjectName("resetAppearanceButton");appearance->content->addWidget(resetAppearance);
        fxSection=new InspectorSection("Potato FX");fxSection->setObjectName("fxSection");fxSection->heading->setChecked(false);detailLayout->addWidget(fxSection);
        auto *fxForm=new QFormLayout;patternPicker=new QComboBox;patternPicker->setObjectName("animationPicker");for(int id=0;id<potatoPatterns().size();++id)patternPicker->addItem(potatoPatterns().at(id),id);patternPicker->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);patternPicker->setMinimumContentsLength(12);fxForm->addRow("Animation",patternPicker);fxSection->content->addLayout(fxForm);
        connect(patternPicker,&QComboBox::currentIndexChanged,this,[this](int index){if(index>=0)scene.setPattern(scene.selected,patternPicker->itemData(index).toInt());});
        auto *browseButton=button("Browse animations…",[this]{showAnimationBrowser();});browseButton->setObjectName("browseAnimations");fxSection->content->addWidget(browseButton);
        patternControls=new QWidget;patternControls->setObjectName("patternControls");auto *patternForm=new QFormLayout(patternControls);patternForm->setContentsMargins(0,0,0,0);
        patternSpeed=new QSpinBox;patternSpeed->setRange(0,300);patternSpeed->setSuffix(" %");patternSpeed->setSingleStep(10);patternForm->addRow("Speed",patternSpeed);
        patternSize=new QSpinBox;patternSize->setObjectName("patternSize");patternSize->setRange(5,45);patternSize->setSuffix(" %");patternSizeLabel=new QLabel("Dot size");patternForm->addRow(patternSizeLabel,patternSize);
        patternSpeed->setObjectName("patternSpeed");
        auto fxSpin=[patternForm](const QString &label,const QString &id,int min,int max){auto *spin=new QSpinBox;spin->setRange(min,max);spin->setObjectName(id);patternForm->addRow(label,spin);return spin;};
        patternDensity=fxSpin("Density","patternDensity",4,80);patternDensity->setToolTip("Pattern density. Higher values add finer or more closely spaced detail; adjust size or line width separately.");
        patternFlow=fxSpin("Flow","patternFlow",0,100);patternFlow->setSuffix(" %");patternFlow->setToolTip("Amount of variation in the flowing cell effects.");
        patternAngle=fxSpin("Angle","patternAngle",-180,180);patternAngle->setSuffix(" °");
        patternPalette=new QComboBox;patternPalette->setObjectName("patternPalette");patternPalette->addItems({"Original palette","White","Cyan","Purple","Amber","Mint"});patternForm->addRow("Colour",patternPalette);
        patternEdge=fxSpin("Soft edge","patternEdge",0,25);patternEdge->setSuffix(" %");patternEdge->setToolTip("Optional fade near the mapped boundary. 0% keeps the whole surface active.");
        patternReverse=new QCheckBox("Reverse movement");patternReverse->setObjectName("patternReverse");patternForm->addRow(patternReverse);
        subjectOnly=new QCheckBox("Subject only");subjectOnly->setObjectName("subjectOnly");
        subjectOnly->setToolTip("Remove the scenery and project just the animated subject. Layers underneath show through.");
        patternForm->addRow(subjectOnly);
        connect(subjectOnly,&QCheckBox::toggled,this,[this](bool enabled){scene.setSubjectOnly(scene.selected,enabled);});
        flightHint=new QLabel("Apply this flight to each surface Santa should cross. Speed, size and direction follow the same sleigh.");
        flightHint->setWordWrap(true);patternForm->addRow(flightHint);
        devfestTitle=new QLineEdit;devfestTitle->setObjectName("devfestTitle");devfestTitle->setMaxLength(48);devfestTitle->setPlaceholderText("DEVFEST / 2026");devfestTitle->setToolTip("Use / to separate two short title lines.");patternForm->addRow(devfestTitle);
        connect(devfestTitle,&QLineEdit::editingFinished,this,[this]{if(auto *s=scene.current();s&&s->pattern==28&&s->devfestTitle!=devfestTitle->text()){scene.checkpoint();s->devfestTitle=devfestTitle->text();scene.touch();}});
        auto updateLook=[this]{if(auto *s=scene.current();s&&s->pattern){auto look=s->fx;look.density=patternDensity->value();look.flow=patternFlow->value();look.angle=patternAngle->value();look.palette=patternPalette->currentIndex();look.edge=patternEdge->value();look.reverse=patternReverse->isChecked();scene.setFxLook(scene.selected,look);}};
        for(auto *spin:{patternDensity,patternFlow,patternAngle,patternEdge})connect(spin,qOverload<int>(&QSpinBox::valueChanged),this,[updateLook](int){updateLook();});
        connect(patternPalette,&QComboBox::currentIndexChanged,this,[updateLook](int){updateLook();});connect(patternReverse,&QCheckBox::toggled,this,[updateLook](bool){updateLook();});
        patternPause=new QCheckBox("Pause animation");patternPause->setObjectName("patternPause");patternForm->addRow(patternPause);fxSection->content->addWidget(patternControls);
        connect(patternSpeed,&QSpinBox::valueChanged,this,[this](int v){if(auto *s=scene.current();s&&s->pattern){scene.checkpoint();s->patternSpeed=v;scene.touch();}});
        connect(patternSize,&QSpinBox::valueChanged,this,[this](int v){if(auto *s=scene.current();s&&s->pattern){scene.checkpoint();s->patternSize=v;scene.touch();}});
        connect(patternPause,&QCheckBox::toggled,this,[this](bool v){if(auto *s=scene.current();s&&s->pattern){scene.checkpoint();s->patternPlaying=!v;scene.touch();}});
        dynamicSection=new DynamicPanel(&scene);dynamicSection->setObjectName("dynamicPanel");detailLayout->addWidget(dynamicSection);
        auto *mapping=new InspectorSection("Mapping");mapping->setObjectName("mappingSection");mapping->heading->setChecked(false);detailLayout->addWidget(mapping);auto *form=new QFormLayout;
        mode=new QComboBox;mode->setObjectName("mapEditMode");mode->addItems({"Corners","Mesh points","Select"});form->addRow("Edit",mode);
        connect(mode,&QComboBox::currentIndexChanged,this,[this](int i){setEditingTool(i==1?EditingTool::Mesh:i==2?EditingTool::Select:EditingTool::Corners);});
        subdivisions=new QSpinBox;subdivisions->setRange(1,16);subdivisions->setSuffix(" × "+QString::number(2)+" cells");form->addRow("Grid",subdivisions);
        connect(subdivisions,&QSpinBox::valueChanged,this,[this](int n){if(auto *s=scene.current();s&&!s->locked){scene.checkpoint();Surface candidate=*s;candidate.subdivide(n);if(candidate.valid()){*s=candidate;scene.touch(true);}else refresh();}});
        fit=new QComboBox;fit->addItems({"Stretch","Fit whole image","Fill / crop"});form->addRow("Media",fit);
        connect(fit,&QComboBox::currentIndexChanged,this,[this](int i){if(auto *s=scene.current()){scene.checkpoint();s->fit=i;scene.touch();}});mapping->content->addLayout(form);
        auto *resetButtons=new QHBoxLayout;
        resetButtons->addWidget(button("Reset mesh",[this]{if(auto *s=scene.current();s&&!s->locked){scene.checkpoint();s->resetMesh();scene.touch();}}));
        auto *fitView=button("Fit view",[this]{canvas->resetView();});fitView->setObjectName("fitView");resetButtons->addWidget(fitView);mapping->content->addLayout(resetButtons);
        auto *help=new QLabel("Drag handles to map • drag inside to move\nWheel: zoom • middle mouse: pan\nArrow keys: nudge • Shift: 10 pixels\nEsc: close projector output");help->setObjectName("mappingHelp");help->setWordWrap(true);help->setStyleSheet("color:#90a0ae;font-size:11px;margin-top:4px;");mapping->content->addWidget(help);
        auto *zoomRow=new QHBoxLayout;zoomRow->addWidget(new QLabel("Zoom"));
        auto *zoomOut=button("−",[this]{canvas->setViewZoom(canvas->viewZoom()/1.2);});zoomOut->setObjectName("canvasZoomOut");zoomOut->setToolTip("Zoom out");zoomRow->addWidget(zoomOut);
        zoomPercent=new QSpinBox;zoomPercent->setObjectName("canvasZoom");zoomPercent->setRange(25,800);zoomPercent->setSuffix(" %");zoomPercent->setValue(100);zoomPercent->setAccessibleName("Canvas zoom");zoomRow->addWidget(zoomPercent,1);
        auto *zoomIn=button("+",[this]{canvas->setViewZoom(canvas->viewZoom()*1.2);});zoomIn->setObjectName("canvasZoomIn");zoomIn->setToolTip("Zoom in");zoomRow->addWidget(zoomIn);mapping->content->addLayout(zoomRow);
        connect(zoomPercent,&QSpinBox::valueChanged,this,[this](int value){canvas->setViewZoom(value/100.0);});connect(canvas,&Canvas::viewChanged,this,[this](double value){QSignalBlocker block(zoomPercent);zoomPercent->setValue(qRound(value*100));});
        setEditingTool(EditingTool::Corners);
        // Later capabilities follow the original sidebar sections, preserving
        // the familiar 0.8.8 control order and the full canvas workspace.
        connectionsSection=new InspectorSection("Connections");connectionsSection->setObjectName("connectionsSection");connectionsSection->heading->setChecked(false);detailLayout->addWidget(connectionsSection);auto *connectionLayout=connectionsSection->content;
        auto *connectionIntro=new QLabel("Join nearby surface edges. Connections keep each surface's content.");connectionIntro->setWordWrap(true);connectionLayout->addWidget(connectionIntro);
        connectionInfo=new QLabel;connectionInfo->setObjectName("connectionDescription");connectionInfo->setWordWrap(true);connectionLayout->addWidget(connectionInfo);
        fitConnection=new QCheckBox("Fit selected edge");fitConnection->setObjectName("fitConnection");fitConnection->setToolTip("Off keeps mapped positions. Fit may move, rotate and resize this surface to match the proposed edge; the confirmation shows what will change.");connectionLayout->addWidget(fitConnection);
        auto *connectionActions=new QHBoxLayout;connectButton=button("Connect…",[this]{connectSelected();});connectButton->setObjectName("connectSurface");connectionActions->addWidget(connectButton);
        disconnectButton=button("Disconnect",[this]{scene.disconnectSurface(scene.selected);});disconnectButton->setObjectName("disconnectSurface");connectionActions->addWidget(disconnectButton);connectionLayout->addLayout(connectionActions);
        tieConnections=new QCheckBox("Tie group while moving");tieConnections->setObjectName("tieConnections");connectionLayout->addWidget(tieConnections);connect(tieConnections,&QCheckBox::toggled,this,[this](bool tied){scene.setConnectionsTied(scene.selected,tied);});
        auto *actorSection=new InspectorSection("Whole scene actors");actorSection->setObjectName("actorsSection");actorSection->heading->setChecked(false);detailLayout->addWidget(actorSection);
        boundaryActors=new QCheckBox("Walking skeleton");boundaryActors->setObjectName("boundaryActors");actorSection->content->addWidget(boundaryActors);connect(boundaryActors,&QCheckBox::toggled,this,[this](bool enabled){scene.setBoundaryActors(enabled);});
        wizardActors=new QCheckBox("Original wizard duel");wizardActors->setObjectName("wizardActors");actorSection->content->addWidget(wizardActors);connect(wizardActors,&QCheckBox::toggled,this,[this](bool enabled){scene.setWizardActors(enabled);});
        auto *actorForm=new QFormLayout;actorSpeed=new QSpinBox;actorSpeed->setObjectName("actorSpeed");actorSpeed->setRange(10,300);actorSpeed->setSuffix(" %");actorForm->addRow("Speed",actorSpeed);
        actorSize=new QSpinBox;actorSize->setObjectName("actorSize");actorSize->setRange(50,200);actorSize->setSuffix(" %");actorForm->addRow("Size",actorSize);actorSection->content->addLayout(actorForm);
        connect(actorSpeed,&QSpinBox::valueChanged,this,[this](int v){scene.setActorSpeed(v);});connect(actorSize,&QSpinBox::valueChanged,this,[this](int v){scene.setActorSize(v);});
        actorPause=button("Pause",[this]{scene.setActorPlayback(!scene.actorsPlaying);});actorPause->setObjectName("actorPause");actorSection->content->addWidget(actorPause);
        auto *actorHint=new QLabel("Scene-wide actors · skeleton follows mapped boundaries; wizards duel on mapped surfaces. Speed, size and playback affect these actors; surface animations and media keep their own controls.");actorHint->setWordWrap(true);actorSection->content->addWidget(actorHint);
        detailLayout->addStretch();
        inspector=new QScrollArea;inspector->setObjectName("surfaceInspector");inspector->setWidget(details);inspector->setWidgetResizable(true);inspector->setFrameShape(QFrame::NoFrame);inspector->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);inspector->setMinimumHeight(90);layout->addWidget(inspector,3);
        split->addWidget(panel);split->addWidget(canvas);split->setStretchFactor(1,1);split->setSizes({310,970});
        PotatoDesktopGlass::prepare(this,canvas);
        auto sidebarSize=QSettings().value("ui/sidebarWidth",310).toInt();split->setSizes({std::clamp(sidebarSize,260,600),qMax(320,width()-sidebarSize)});
        connect(split,&QSplitter::splitterMoved,this,[this,split]{if(!smoke)QSettings().setValue("ui/sidebarWidth",split->sizes().value(0));});
        animationBrowserDialog=new QDialog(this);animationBrowserDialog->setObjectName("animationBrowserDialog");animationBrowserDialog->setWindowTitle("Potato FX — Animation browser");animationBrowserDialog->setModal(false);animationBrowserDialog->setMinimumSize(640,420);animationBrowserDialog->resize(840,600);
        auto *browserDialogLayout=new QVBoxLayout(animationBrowserDialog);browserDialogLayout->setContentsMargins(14,14,14,14);
        browserSection=new InspectorSection("Potato FX");browserSection->setObjectName("animationBrowser");browserSection->heading->hide();browserSection->setMinimumHeight(176);browserDialogLayout->addWidget(browserSection,1);
        auto *libraryBar=new QHBoxLayout;auto *libraryHeading=new QLabel("LIBRARY");libraryHeading->setObjectName("surfaceHeading");libraryBar->addWidget(libraryHeading);
        animationSearch=new QLineEdit;animationSearch->setObjectName("animationSearch");animationSearch->setPlaceholderText("Search animations…");animationSearch->setClearButtonEnabled(true);animationSearch->setAccessibleName("Search animations");animationSearch->setMaximumWidth(280);libraryBar->addWidget(animationSearch,1);
        animationCategory=new QComboBox;animationCategory->setObjectName("animationCategory");animationCategory->setAccessibleName("Animation category");
        for(const auto &entry:QList<QPair<QString,QString>>{{"All","all"},{"Patterns","patterns"},{"Autumn","autumn"},{"Halloween","halloween"},{"Christmas","christmas"},{"DevFest 2026","devfest2026"}})animationCategory->addItem(entry.first,entry.second);libraryBar->addWidget(animationCategory);
        browserStatus=new QLabel;browserStatus->setObjectName("browserStatus");browserStatus->setMinimumWidth(0);browserStatus->setMaximumWidth(120);browserStatus->setMaximumHeight(34);browserStatus->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);libraryBar->addWidget(browserStatus,1);
        applyAnimation=button("Apply to surface",[this]{if(auto *item=animationList->currentItem())chooseAnimation(item->data(Qt::UserRole).toInt());});applyAnimation->setObjectName("applyAnimation");libraryBar->addWidget(applyAnimation);browserSection->content->addLayout(libraryBar);
        animationList=new StudioLibraryWidget;animationList->setObjectName("animationLibrary");animationList->setMinimumHeight(90);animationList->setViewMode(QListView::IconMode);animationList->setItemDelegate(new StudioLibraryDelegate(animationList));animationList->setIconSize({160,90});animationList->setGridSize({178,124});animationList->setResizeMode(QListView::Adjust);animationList->setMovement(QListView::Static);animationList->setWrapping(true);animationList->setFlow(QListView::LeftToRight);animationList->setWordWrap(false);animationList->setTextElideMode(Qt::ElideRight);animationList->setSpacing(4);animationList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);animationList->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);animationList->setDragEnabled(true);animationList->setDragDropMode(QAbstractItemView::DragOnly);browserSection->content->addWidget(animationList,1);
        connect(animationSearch,&QLineEdit::textChanged,this,[this]{filterAnimations();});connect(animationCategory,&QComboBox::currentIndexChanged,this,[this]{filterAnimations();});
        connect(animationList,&QListWidget::currentRowChanged,this,[this]{applyAnimation->setEnabled(scene.current()&&animationList->currentItem());applyAnimation->setText(animationList->currentItem()&&animationList->currentItem()->data(Qt::UserRole).toInt()>=1000?"Choose route panels…":"Apply to surface");});filterAnimations();
        auto *browserFooter=new QHBoxLayout;auto *browserHelp=new QLabel("Browse without changing your mapping. Apply to the selected surface or drag an animation onto the canvas.");browserHelp->setWordWrap(true);browserFooter->addWidget(browserHelp,1);
        auto *browserClose=new QPushButton("Close");browserClose->setObjectName("animationBrowserClose");connect(browserClose,&QPushButton::clicked,animationBrowserDialog,&QWidget::hide);browserFooter->addWidget(browserClose);browserDialogLayout->addLayout(browserFooter);
        connect(&scene,&Scene::structureChanged,this,[this]{refresh();});
        connect(&scene,&Scene::message,this,[this](const QString &m){statusBar()->showMessage(m,20000);});
        connect(canvas,&Canvas::graphicsInitialized,this,[this](const QString &m){statusBar()->showMessage(m,12000);});
        connect(qApp,&QGuiApplication::screenAdded,this,[this](QScreen *s){watchScreen(s);updateDisplays();});
        connect(qApp,&QGuiApplication::screenRemoved,this,[this](QScreen *s){if(activeOutputScreen==s){output->hide();activeOutputScreen.clear();statusBar()->showMessage("Projector disconnected. Reconnect it, select it, and start output again.");}watchedScreens.remove(s);updateDisplays();});
        connect(output,&Canvas::graphicsInitialized,this,[this](const QString &details){if(!output->graphicsReady){output->hide();outputInfo->setText("Output could not start: "+details);}});
        for(auto *s:QGuiApplication::screens())watchScreen(s);
        updateDisplays();
        auto *timer=new QTimer(this);connect(timer,&QTimer::timeout,this,[this]{actorPause->setText(scene.actorsPlaying?"Pause":"Play");auto *m=selectedMedia();bool video=m&&m->player;seek->setEnabled(video);playButton->setEnabled(video);restartButton->setEnabled(video);if(video&&!seek->isSliderDown()){qint64 d=m->player->duration();seek->setValue(d>0?int(m->player->position()*1000/d):0);}});timer->start(250);
        auto *fileMenu=menuBar()->addMenu("File");auto *editMenu=menuBar()->addMenu("Edit");
        for(auto *a:bar->actions()){if(QStringList{"New","Open","Save","Save as","Load media"}.contains(a->text()))fileMenu->addAction(a);if(QStringList{"Undo","Redo","+ Surface","Potato FX","Dynamic FX"}.contains(a->text()))editMenu->addAction(a);}
        fileMenu->addSeparator();fileMenu->addAction("Open app folder",this,[]{QDesktopServices::openUrl(QUrl::fromLocalFile(potatoInstallRoot()));});
        fileMenu->addAction("Open Projects folder",this,[]{QDesktopServices::openUrl(QUrl::fromLocalFile(PotatoProjects::directory(potatoInstallRoot())));});
        auto *recentMenu=fileMenu->addMenu("Recent projects");
        connect(recentMenu,&QMenu::aboutToShow,this,[this,recentMenu]{recentMenu->clear();for(const auto &path:PotatoProjects::recent(potatoInstallRoot())){auto *a=recentMenu->addAction(QFileInfo(path).fileName());a->setToolTip(path);connect(a,&QAction::triggered,this,[this,path]{openProject(path);});}if(recentMenu->isEmpty())recentMenu->addAction("No recent projects")->setEnabled(false);});
        auto *examplesMenu=fileMenu->addMenu("Examples");
        for(const auto &name:QStringList{"Hot-Ass Potato","Potato Focus","Maple Supper","Harvest Lanterns","Pumpkin Mischief","Ghost Parade","Rainlit Window","October Porch","Seasonal Studio","Connected Skeleton","Wizard Duel","Shared Snowfall","North Pole Express","Evergreen Overture","Clocktower Carols","Nutcracker Waltz","Santa's Sleigh Ride","DevFest Portal Courier","DevFest Staggered Gecko","DevFest Falling Blocks"}){auto *example=examplesMenu->addAction(name);connect(example,&QAction::triggered,this,[this,name]{if(!openProject(QDir(QCoreApplication::applicationDirPath()).filePath("examples/"+name+".pmap")))return;if(name=="Hot-Ass Potato"||name=="Potato Focus"||name=="DevFest Portal Courier"||name=="DevFest Staggered Gecko")showDynamicControls();else if(name=="Connected Skeleton"||name=="Wizard Duel")showSidebarSection(connectionsSection);else{fxSection->heading->setChecked(true);inspector->ensureWidgetVisible(fxSection);}});}
        fileMenu->addSeparator();fileMenu->addAction("Exit",this,&QWidget::close);
        auto *settingsMenu=menuBar()->addMenu("Settings");
        auto *appearanceMenu=settingsMenu->addMenu("Appearance");
        auto *interfaceMenu=appearanceMenu->addMenu("Interface theme");interfaceMenu->setObjectName("interfaceThemeMenu");
        auto *interfaceGroup=new QActionGroup(this);interfaceGroup->setExclusive(true);
        for(const auto &entry:QList<QPair<QString,QString>>{{"Classic 1 — 0.8.8","classic1"},{"Material — Windows 11","material"},{"AuroraClear 1","auroraclear1"},{"Ambient Glass 1","ambientglass1"},{"Lumen Atelier","lumenatelier1"},{"Nocturne Cinema","nocturnecinema1"},{"Sienna Studio","siennastudio1"},{"Tidal Lens","tidallens1"}}){
            auto *interfaceAction=interfaceMenu->addAction(entry.first);interfaceAction->setObjectName("interfaceTheme_"+entry.second);interfaceAction->setData(entry.second);interfaceAction->setCheckable(true);interfaceAction->setChecked(entry.second==qApp->property("potatoInterfaceTheme").toString());interfaceGroup->addAction(interfaceAction);
            if(PotatoThemes::isTheme(entry.second))interfaceAction->setToolTip("An original animated workspace material. Pause or adjust it under Appearance → Theme motion.");
            else if(entry.second=="auroraclear1")interfaceAction->setToolTip("Clear teal, azure and iris glass with rich colour icons. Keeps your familiar workspace and projected content.");
            else if(entry.second=="ambientglass1")interfaceAction->setToolTip("Original moving light behind clear or smoked glass. Adjust or pause it under Appearance → Ambient Glass.");
            connect(interfaceAction,&QAction::triggered,this,[this,id=entry.second]{applyAppearance({id,qApp->property("potatoTheme").toString()});});
        }
        if(testAttribute(Qt::WA_TranslucentBackground)){
            auto *backdropMenu=appearanceMenu->addMenu("Lumen backdrop");
            auto *backdrops=new QActionGroup(backdropMenu);
            const bool savedFrost=qApp->property("potatoLumenWindowsFrost").toBool();
            auto *clear=backdropMenu->addAction("Clear desktop");clear->setObjectName("lumenClearDesktop");
            auto *frost=backdropMenu->addAction("Windows frost (system dependent)");frost->setObjectName("lumenWindowsFrost");
            for(auto *choice:{clear,frost}){choice->setCheckable(true);backdrops->addAction(choice);}
            clear->setChecked(!savedFrost);frost->setChecked(savedFrost);
            frost->setToolTip("Ask Windows to blur what is behind Lumen. If it appears solid, choose Clear desktop.");
            connect(backdrops,&QActionGroup::triggered,this,[this,frost](QAction *choice){
                const bool enabled=choice==frost;
                qApp->setProperty("potatoLumenWindowsFrost",enabled);
                PotatoDesktopGlass::sync(this);
                if(!smoke){QSettings settings;PotatoAppearance::writeLumenWindowsFrost(settings,enabled);}
            });
        }
        auto *ambientMenu=appearanceMenu->addMenu("Ambient Glass");ambientMenu->setObjectName("ambientGlassMenu");
        auto *ambientGroup=new QActionGroup(this);ambientGroup->setExclusive(true);
        const auto ambientPreferences=PotatoAmbientControls::current();
        for(const auto &id:QStringList{"clear","smoked"}){
            auto *choice=ambientMenu->addAction(id=="clear"?"Clear glass":"Smoked glass");choice->setObjectName("ambientGlass_"+id);choice->setData(id);choice->setCheckable(true);choice->setChecked(ambientPreferences.glass==id);ambientGroup->addAction(choice);
            connect(choice,&QAction::triggered,this,[this,id]{auto value=PotatoAmbientControls::current();value.glass=id;applyAmbientPreferences(value);});
        }
        ambientMenu->addSeparator();auto *ambientPause=ambientMenu->addAction("Pause background motion");ambientPause->setObjectName("ambientPause");ambientPause->setCheckable(true);ambientPause->setChecked(ambientPreferences.paused);
        connect(ambientPause,&QAction::toggled,this,[this](bool paused){auto value=PotatoAmbientControls::current();value.paused=paused;applyAmbientPreferences(value);});
        auto *ambientSettings=ambientMenu->addAction("Adjust background…",this,[this]{
            auto *dialog=findChild<QDialog*>("ambientBackgroundDialog");
            if(!dialog)dialog=PotatoAmbientControls::createDialog(this,[this](const auto &value){applyAmbientPreferences(value);});
            dialog->show();dialog->raise();dialog->activateWindow();studioApplyAppearanceIcons(dialog);
        });ambientSettings->setObjectName("ambientSettings");
        auto *motionMenu=appearanceMenu->addMenu("Theme motion");motionMenu->setObjectName("themeMotionMenu");
        auto *motionPause=motionMenu->addAction("Pause background motion");motionPause->setObjectName("themeMotionPause");motionPause->setCheckable(true);motionPause->setChecked(ambientPreferences.paused);
        connect(motionPause,&QAction::toggled,this,[this](bool paused){auto value=PotatoAmbientControls::current();value.paused=paused;applyAmbientPreferences(value);});
        auto *motionSettings=motionMenu->addAction("Adjust background…",this,[this]{
            auto *dialog=findChild<QDialog*>("themeMotionDialog");
            if(!dialog)dialog=PotatoAmbientControls::createDialog(this,[this](const auto &value){applyAmbientPreferences(value);},true);
            dialog->show();dialog->raise();dialog->activateWindow();studioApplyAppearanceIcons(dialog);
        });motionSettings->setObjectName("themeMotionSettings");
        auto *accentMenu=appearanceMenu->addMenu("Material accent");accentMenu->setObjectName("materialAccentMenu");accentMenu->setToolTipsVisible(true);
        accentMenu->menuAction()->setToolTip("Colour adjustments for Material. The other interface themes keep their own design palettes and remember this choice for Material.");
        auto *accentGroup=new QActionGroup(this);accentGroup->setExclusive(true);
        for(const auto &entry:QList<QPair<QString,QString>>{{"Original gold","classic1"},{"Halloween","halloween"},{"Autumn","autumn"},{"Christmas","christmas"}}){
            auto *accentAction=accentMenu->addAction(entry.first);accentAction->setObjectName("theme_"+entry.second);accentAction->setData(entry.second);accentAction->setCheckable(true);accentAction->setChecked(entry.second==qApp->property("potatoTheme").toString());accentAction->setToolTip("Adjusts Material colours. The other interface themes keep their own palettes.");accentGroup->addAction(accentAction);
            connect(accentAction,&QAction::triggered,this,[this,id=entry.second]{applyAppearance({qApp->property("potatoInterfaceTheme").toString(),id});});
        }
        appearanceMenu->addSeparator();auto *reduceMotion=appearanceMenu->addAction("Reduce interface motion");reduceMotion->setObjectName("reduceInterfaceMotion");reduceMotion->setCheckable(true);reduceMotion->setChecked(QSettings().value("ui/reducedMotion",false).toBool());reduceMotion->setToolTip("Keeps glass reflections static. Scene animations retain their own playback controls.");
        qApp->setProperty("potatoReducedMotion",reduceMotion->isChecked());connect(reduceMotion,&QAction::toggled,this,[this](bool reduced){qApp->setProperty("potatoReducedMotion",reduced);if(!smoke)QSettings().setValue("ui/reducedMotion",reduced);});
        for(const auto &option:QList<QStringList>{{"Reduce glass transparency","reduceInterfaceTransparency","ui/reducedTransparency","potatoReducedTransparency"},{"Increase glass contrast","increaseInterfaceContrast","ui/increasedContrast","potatoIncreasedContrast"}}){
            auto *effectAction=appearanceMenu->addAction(option[0]);effectAction->setObjectName(option[1]);effectAction->setCheckable(true);effectAction->setChecked(QSettings().value(option[2],false).toBool());
            effectAction->setToolTip("Glass editor appearance. Does not change projected content.");
            qApp->setProperty(option[3].toLatin1().constData(),effectAction->isChecked());
            connect(effectAction,&QAction::toggled,this,[this,option](bool checked){
                qApp->setProperty(option[3].toLatin1().constData(),checked);
                applyAppearance({qApp->property("potatoInterfaceTheme").toString(),qApp->property("potatoTheme").toString()},true);
                if(!smoke)QSettings().setValue(option[2],checked);
            });
        }
        auto *specialEvents=settingsMenu->addAction("Special events…",this,[this]{showAnimationBrowser(true);});specialEvents->setObjectName("specialEvents");
        auto *helpMenu=menuBar()->addMenu("Help");
        helpMenu->addAction("Quick guide",this,[this]{QMessageBox::information(this,"Potato Mapper — Quick guide","1. Connect your projector and extend your desktop.\n2. Add a surface and load or drop media.\n3. Drag corners or choose Mesh points to align it.\n4. Choose your projector and Start output.\n\nRight-click a surface to choose content, connect, rename or delete it.\nClear media keeps the mesh and supports Undo.\nSave your project; media files stay linked on disk.\n\nB: blackout   Esc: stop output   F: fit editor view");});
        helpMenu->addAction("Check for updates…",this,[this]{if(updateDialog){updateDialog->raise();updateDialog->activateWindow();return;}updateDialog=new UpdateDialog(this,[this]{return prepareRestart();},[this]{return scene.projectPath;});studioApplyAppearanceIcons(updateDialog);updateDialog->show();});
        helpMenu->addAction("Use previous app version…",this,[this]{rollback();});
        helpMenu->addAction("GitHub releases",this,[]{QDesktopServices::openUrl(QUrl("https://github.com/TheGamingDonKey/potato-mapper/releases"));});
        helpMenu->addAction("About Potato Mapper",this,[this]{QMessageBox::about(this,"About Potato Mapper","Potato Mapper "+QCoreApplication::applicationVersion()+"\nA home projection mapper for one projector.\n\nMIT licensed. Qt and FFmpeg have their own licenses.\nYour projects and media are stored locally.\nUse Help → Check for updates to get new releases.");});
        connect(&scene,&Scene::changed,this,[this]{setWindowModified(scene.dirty);});
        for(auto *detailForm:details->findChildren<QFormLayout*>()){detailForm->setRowWrapPolicy(QFormLayout::WrapLongRows);detailForm->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);}
        scene.add();scene.dirty=false;refresh();
        installPotatoMaterial(this);
        updateAppearanceLabels();
        studioApplyAppearanceIcons(this);updateProjectCommandStyle();
        // QToolBar caches generic margins in its constructor, before it can
        // have an objectName. Resolve #projectToolbar and its layout together
        // now, so the first theme refresh cannot shift the editor by two pixels.
        bar->style()->unpolish(bar);bar->style()->polish(bar);
        QEvent toolbarStyleChange(QEvent::StyleChange);QCoreApplication::sendEvent(bar,&toolbarStyleChange);
        statusBar()->showMessage("Add a surface, then drop an image or video onto it.");
    }
    ~MainWindow()override{delete output;}
    void showSidebarSection(InspectorSection *section){
        section->heading->setChecked(true);
        QTimer::singleShot(0,this,[this,section]{
            inspector->widget()->layout()->activate();
            inspector->verticalScrollBar()->setValue(section->heading->mapTo(inspector->widget(),QPoint()).y());
        });
    }
    void showDynamicControls(){showSidebarSection(dynamicSection);}
    bool save(bool as){
        QString path=scene.projectPath;
        if(as||path.isEmpty())path=QFileDialog::getSaveFileName(this,"Save mapping",path.isEmpty()?QDir(projectFolder()).filePath("My mapping.pmap"):path,"Potato Mapper (*.pmap *.hmap)");
        if(path.isEmpty())return false;if(!path.endsWith(".pmap",Qt::CaseInsensitive)&&!path.endsWith(".hmap",Qt::CaseInsensitive))path+=".pmap";
        QString error;if(!scene.save(path,error)){QMessageBox::warning(this,"Save failed",path+"\n\n"+error);return false;}PotatoProjects::remember(potatoInstallRoot(),path);statusBar()->showMessage("Saved "+QFileInfo(path).fileName(),5000);return true;
    }
    void open(){
        if(!canDiscard())return;auto path=QFileDialog::getOpenFileName(this,"Open mapping",projectFolder(),"Potato Mapper (*.pmap *.hmap)");if(path.isEmpty())return;
        openProject(path,false);
    }
    bool openProject(const QString &path,bool ask=true){
        if(ask&&!canDiscard())return false;
        QString error;if(!scene.load(path,error)){QMessageBox::warning(this,"Open failed",path+"\n\n"+error+"\n\nYour current mapping was kept.");return false;}
        const auto collected=PotatoProjects::collect(path,potatoInstallRoot(),error);
        if(collected.isEmpty())QMessageBox::warning(this,"Project opened — collection needs attention",error+"\n\nThe original project remains open. Use Save as to choose another location.");
        else if(collected!=path){if(!scene.load(collected,error))QMessageBox::warning(this,"Collected project could not open",collected+"\n\n"+error);}
        PotatoProjects::remember(potatoInstallRoot(),scene.projectPath);canvas->resetView();return true;
    }
    void showOutput(){
        QScreen *target=nullptr;for(auto *s:QGuiApplication::screens())if(s->name()==selectedDisplay){target=s;break;}
        if(!target){updateDisplays();return;}
        if(!smoke&&target==this->screen()&&QMessageBox::question(this,"Start output on the editor display?","This display will show the projection fullscreen. Press Esc to return to the editor.\n\nFor a separate projector, connect it and choose Windows + P → Extend.",QMessageBox::Yes|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Yes)return;
        output->hide();activeOutputScreen=target;
        const QSize size=target->size()*target->devicePixelRatio();
        if(scene.outputSize!=size){scene.outputSize=size;scene.touch();}else emit scene.changed();
        output->winId();output->windowHandle()->setScreen(target);output->setGeometry(target->geometry());
        if(entranceAutomatic->isChecked())scene.playEntrance();else scene.skipEntrance();
        output->showFullScreen();
        if(target==this->screen()){output->raise();output->activateWindow();}else{raise();activateWindow();}
        updateOutputStatus();
    }
protected:
    void resizeEvent(QResizeEvent *event)override{
        QMainWindow::resizeEvent(event);updateProjectCommandStyle();
    }
    bool eventFilter(QObject *obj,QEvent *event)override{
        if(obj==output&&event->type()==QEvent::Hide)scene.skipEntrance();
        if(obj==output&&(event->type()==QEvent::Show||event->type()==QEvent::Hide))QTimer::singleShot(0,this,[this]{updateOutputStatus();});
        return QMainWindow::eventFilter(obj,event);
    }
    void closeEvent(QCloseEvent *e)override{if(smoke||property("potatoUpdateExit").toBool()||canDiscard()){output->close();e->accept();}else e->ignore();}
private:
    quint64 appearanceRevision=0;
    void updateProjectCommandStyle(){
        auto *bar=findChild<QToolBar*>("projectToolbar");if(!bar)return;
        const bool rich=studioRichIcons();
        if(!bar->property("potatoOriginalToolButtonStyle").isValid()){
            bar->setProperty("potatoOriginalToolButtonStyle",int(bar->toolButtonStyle()));bar->setProperty("potatoOriginalIconSize",bar->iconSize());
        }
        // At narrow desktop widths retain every labelled command. At wider
        // widths the same actions gain the approved compact Fluent tiles.
        const bool tiles=rich&&width()>=1180;
        bar->setToolButtonStyle(tiles?Qt::ToolButtonTextBesideIcon:rich?Qt::ToolButtonTextOnly:Qt::ToolButtonStyle(bar->property("potatoOriginalToolButtonStyle").toInt()));
        bar->setIconSize(rich?QSize(20,20):bar->property("potatoOriginalIconSize").toSize());
        for(auto *action:bar->actions())if(auto *button=qobject_cast<QToolButton*>(bar->widgetForAction(action))){
            button->setProperty("potatoIconFamily",action->property("potatoIconFamily"));
        }
    }
    void applyAmbientPreferences(const PotatoAppearance::AmbientPreferences &requested){
        const auto value=PotatoAppearance::normalizedAmbientPreferences(requested);
        PotatoAmbientControls::publish(value);
        for(auto *action:findChildren<QAction*>()){
            if(action->objectName().startsWith("ambientGlass_")){QSignalBlocker block(action);action->setChecked(action->data().toString()==value.glass);}
            else if(action->objectName()=="ambientPause"||action->objectName()=="themeMotionPause"){QSignalBlocker block(action);action->setChecked(value.paused);}
        }
        PotatoAmbientControls::syncDialog(findChild<QDialog*>("ambientBackgroundDialog"));
        PotatoAmbientControls::syncDialog(findChild<QDialog*>("themeMotionDialog"));
        if(!smoke){QSettings settings;PotatoAppearance::writeAmbientPreferences(settings,value);}
    }
    void updateAppearanceLabels(){
        const auto profile=qApp->property("potatoInterfaceTheme").toString();
        if(PotatoThemes::active()){
            const auto &t=PotatoThemes::current();
            auto labelStyle=[this](const QString &name,const QString &style){for(auto *label:findChildren<QLabel*>(name))label->setStyleSheet(style);};
            const auto ink=t.ink.name(),muted=t.muted.name();
            labelStyle("brandName",QString("font-size:16px;font-weight:700;color:%1;padding-right:12px;").arg(profile=="siennastudio1"?QStringLiteral("#FFF7E9"):ink));
            labelStyle("surfaceHeading","font-weight:600;color:"+ink+";");
            labelStyle("potatoScanLabel","font-size:11px;font-weight:600;color:"+ink+";");
            labelStyle("entranceInfo","font-size:11px;color:"+muted+";");
            labelStyle("mappingHelp","font-size:11px;margin-top:4px;color:"+muted+";");
            labelStyle("updateDialogTitle","font-size:20px;font-weight:700;color:"+ink+";");
            labelStyle("dynamicStage","font-size:11px;color:"+ink+";");
            if(mediaLabel)mediaLabel->setStyleSheet("color:"+muted+";");
            updateOutputStatus();return;
        }
        const bool glass=profile=="liquidglass1",clear=PotatoAppearance::clearGlass(profile);
        // These labels predate the shared styles and have local sheets. Keep
        // their existing metrics/legacy colours while completing the new palette.
        auto labelStyle=[this,glass,clear](const QString &name,const QString &legacy,const QString &optical,const QString &aurora){
            for(auto *label:findChildren<QLabel*>(name))label->setStyleSheet(clear?aurora:glass?optical:legacy);
        };
        labelStyle("brandName","font-size:16px;font-weight:700;color:#f6d396;padding-right:12px;","font-size:16px;font-weight:700;color:#F2F3EF;padding-right:12px;","font-size:16px;font-weight:700;color:#F7FAFF;padding-right:12px;");
        labelStyle("surfaceHeading","font-weight:600;color:#90a8b5;","font-weight:600;color:#C7D4CB;","font-weight:600;color:#E5EEFF;");
        labelStyle("potatoScanLabel","color:#91d6d8;font-size:11px;font-weight:600;","color:#AFDEC7;font-size:11px;font-weight:600;","color:#BAFFF2;font-size:11px;font-weight:600;");
        labelStyle("entranceInfo","color:#9caab6;font-size:11px;","color:#C2CCC5;font-size:11px;","color:#E5EEFF;font-size:11px;");
        labelStyle("mappingHelp","color:#90a0ae;font-size:11px;margin-top:4px;","color:#BECAC2;font-size:11px;margin-top:4px;","color:#D2E5FA;font-size:11px;margin-top:4px;");
        labelStyle("updateDialogTitle","font-size:20px;font-weight:700;color:#f6d396","font-size:20px;font-weight:700;color:#F2F3EF","font-size:20px;font-weight:700;color:#F7FAFF");
        labelStyle("dynamicStage","color:#a4d6e9;font-size:11px;","color:#a4d6e9;font-size:11px;","color:#D3EEFF;font-size:11px;");
        if(mediaLabel)mediaLabel->setStyleSheet(clear?"color:#E5EEFF;":glass?"color:#C9D2CC;":"color:#b9c5cd;");
        if(!output->isVisible())outputInfo->setStyleSheet(clear?"color:#E5EEFF;font-size:12px;padding:2px;":glass?"color:#C6D2C9;font-size:12px;padding:2px;":"color:#b5c6d1;font-size:12px;padding:2px;");
        else updateOutputStatus();
    }
    void applyAppearance(const PotatoAppearance::Preferences &requested,bool refreshEffects=false){
        const PotatoAppearance::Preferences preferences{PotatoAppearance::interfaceThemeId(requested.interfaceTheme),PotatoAppearance::accentId(requested.accent)};
        if(!refreshEffects&&qApp->property("potatoInterfaceTheme").toString()==preferences.interfaceTheme&&qApp->property("potatoTheme").toString()==preferences.accent){
            if(!smoke){QSettings settings;PotatoAppearance::writePreferences(settings,preferences);}
            return;
        }
        QList<QPair<QPointer<QWidget>,QRect>> windows{{QPointer<QWidget>(this),geometry()}};
        for(auto *dialog:findChildren<QDialog*>())if(dialog->isVisible())windows.append({QPointer<QWidget>(dialog),dialog->geometry()});
        QList<QPair<QPointer<QSplitter>,QList<int>>> splitters;
        for(auto *splitter:findChildren<QSplitter*>())splitters.append({QPointer<QSplitter>(splitter),splitter->sizes()});
        QList<QPair<QPointer<QScrollBar>,int>> scrolls;
        for(auto *scroll:findChildren<QScrollBar*>())scrolls.append({QPointer<QScrollBar>(scroll),scroll->value()});
        const auto revision=++appearanceRevision;
        auto restoreContext=[this,revision,windows,splitters,scrolls]{
            if(revision!=appearanceRevision)return;
            for(const auto &entry:windows)if(entry.first&&!entry.first->isMaximized()&&!entry.first->isFullScreen())entry.first->setGeometry(entry.second);
            if(layout())layout()->activate();
            for(const auto &entry:splitters)if(entry.first)entry.first->setSizes(entry.second);
            for(const auto &entry:scrolls)if(entry.first)entry.first->setValue(entry.second);
        };
        // Keep the same widgets and scene; only their editor presentation changes.
        setUpdatesEnabled(false);
        qApp->setProperty("potatoInterfaceTheme",preferences.interfaceTheme);
        qApp->setProperty("potatoTheme",preferences.accent);
        qApp->setStyleSheet(potatoStyle(preferences.accent,preferences.interfaceTheme));
        updateAppearanceLabels();
        studioApplyAppearanceIcons(this);updateProjectCommandStyle();
        for(auto *action:findChildren<QAction*>()){
            if(action->objectName().startsWith("interfaceTheme_"))action->setChecked(action->data().toString()==preferences.interfaceTheme);
            else if(action->objectName().startsWith("theme_"))action->setChecked(action->data().toString()==preferences.accent);
        }
        restoreContext();setUpdatesEnabled(true);update();
        QList<QPair<QPointer<QWidget>,QRect>> settledWindows;
        for(const auto &entry:windows)if(entry.first)settledWindows.append({entry.first,entry.first->geometry()});
        // Styles can post layout requests. Preserve scroll after those settle,
        // while allowing a subsequent resize or move to take precedence.
        QTimer::singleShot(0,this,[this,revision,settledWindows,restoreContext]{
            if(revision!=appearanceRevision)return;
            for(const auto &entry:settledWindows)if(entry.first&&entry.first->geometry()!=entry.second)return;
            restoreContext();
        });
        if(!smoke){QSettings settings;PotatoAppearance::writePreferences(settings,preferences);}
    }
    enum class EditingTool {Select,Corners,Mesh};
    void setEditingTool(EditingTool tool){
        const QSignalBlocker modeBlock(mode);
        mode->setCurrentIndex(tool==EditingTool::Mesh?1:tool==EditingTool::Select?2:0);
        canvas->setProperty("selectionOnly",tool==EditingTool::Select);canvas->meshMode=tool==EditingTool::Mesh;
        canvas->update();
    }
    QListWidget *list=nullptr;
    QSpinBox *zoomPercent=nullptr;
    QComboBox *mode,*fit,*displays;
    QSpinBox *subdivisions;
    QComboBox *patternPicker,*blendPicker;
    QLabel *patternSizeLabel;
    QWidget *patternControls,*videoControls;
    InspectorSection *mediaSection,*fxSection;
    DynamicPanel *dynamicSection;
    QScrollArea *inspector;
    InspectorSection *connectionsSection;
    QDialog *animationBrowserDialog;
    QSpinBox *actorSpeed,*actorSize;
    QPushButton *actorPause;
    InspectorSection *browserSection;
    QLineEdit *animationSearch;
    QComboBox *animationCategory;
    QListWidget *animationList;
    QString librarySurfaceUid;
    int libraryAssignedPattern=-1;
    bool librarySelectionPending=false;
    QLabel *browserStatus,*connectionInfo;
    QPushButton *applyAnimation,*connectButton,*disconnectButton;
    QCheckBox *fitConnection,*tieConnections,*boundaryActors,*wizardActors;
    QSpinBox *patternSpeed,*patternSize;
    QSpinBox *patternDensity,*patternFlow,*patternAngle,*patternEdge;
    QComboBox *patternPalette;
    QCheckBox *patternReverse;
    QCheckBox *patternPause,*subjectOnly;
    QLabel *flightHint;
    QLineEdit *devfestTitle;
    QPointer<QDialog> routeChooser;
    QCheckBox *visible,*locked,*mute;
    ElidedLabel *mediaLabel;
    QSlider *seek,*brightness,*opacity;
    QLabel *brightnessValue,*opacityValue;
    QPushButton *resetAppearance;
    QPointer<UpdateDialog> updateDialog;
    QPushButton *clearButton=nullptr,*playButton=nullptr,*restartButton=nullptr;
    QPushButton *startOutputButton=nullptr,*stopOutputButton=nullptr,*blackoutButton=nullptr;
    QPushButton *entrancePlay=nullptr,*entranceSkip=nullptr;
    QCheckBox *entranceAutomatic=nullptr;
    QLabel *entranceInfo=nullptr;
    QLabel *outputInfo=nullptr;
    QString selectedDisplay;
    QPointer<QScreen> activeOutputScreen;
    QSet<QScreen*> watchedScreens;
    QIcon surfaceThumbnail(const Surface &surface){
        if(surface.pattern||surface.media.isEmpty())return studioThumbnail(surface.pattern);
        auto *media=scene.source(surface.media);if(media->player)return studioIcon("play");if(!media->image.isNull())return QIcon(QPixmap::fromImage(media->image.scaled(272,153,Qt::KeepAspectRatio,Qt::SmoothTransformation)));
        return studioIcon("play");
    }
    void syncLibrarySelection(){
        if(!librarySelectionPending)return;
        for(int row=0;row<animationList->count();++row)if(auto *item=animationList->item(row);item->data(Qt::UserRole).toInt()==libraryAssignedPattern){
            animationList->setCurrentItem(item);animationList->scrollToItem(item,QAbstractItemView::PositionAtCenter);librarySelectionPending=false;break;
        }
    }
    void chooseAnimation(int key){
        if(key<1000){scene.setPattern(scene.selected,key);showSidebarSection(fxSection);return;}
        const auto *entry=devfestEntry(key-1000,true);if(!entry)return;
        if(scene.surfaces.isEmpty()){statusBar()->showMessage("Add a surface before choosing a DevFest route.",7000);return;}
        if(routeChooser)routeChooser->close();
        auto *dialog=new QDialog(this);routeChooser=dialog;dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->setWindowModality(Qt::WindowModal);dialog->setObjectName("devfestRouteChooser");dialog->setWindowTitle(QString::fromUtf8(entry->name)+" — choose panels");dialog->resize(400,380);
        auto *layout=new QVBoxLayout(dialog);auto *help=new QLabel(QString::fromUtf8(entry->description)+"\n\nChecked panels receive moving artwork above their existing content. Change their order in Dynamic FX after applying.");help->setWordWrap(true);layout->addWidget(help);
        auto *choices=new QListWidget;choices->setObjectName("devfestRouteChoices");layout->addWidget(choices);
        QStringList order=isDevfestRoute(scene.dynamic.effect)?scene.dynamic.members:QStringList();if(order.isEmpty()&&scene.current())order<<scene.current()->routeUid;
        for(const auto &surface:scene.surfaces)if(!order.contains(surface.routeUid))order<<surface.routeUid;
        for(const auto &uid:order)for(const auto &surface:scene.surfaces)if(surface.routeUid==uid){auto *item=new QListWidgetItem(surface.name+(surface.visible?QString():QString(" · hidden")),choices);item->setData(Qt::UserRole,uid);item->setFlags(item->flags()|Qt::ItemIsUserCheckable);const bool checked=isDevfestRoute(scene.dynamic.effect)?scene.dynamic.members.contains(uid):scene.current()&&scene.current()->routeUid==uid;item->setCheckState(checked?Qt::Checked:Qt::Unchecked);}
        auto *all=new QPushButton("Select visible panels");layout->addWidget(all);connect(all,&QPushButton::clicked,dialog,[this,choices]{for(int i=0;i<choices->count();++i)for(const auto &s:scene.surfaces)if(s.routeUid==choices->item(i)->data(Qt::UserRole).toString())choices->item(i)->setCheckState(s.visible?Qt::Checked:Qt::Unchecked);});
        auto *buttons=new QDialogButtonBox(QDialogButtonBox::Apply|QDialogButtonBox::Cancel);layout->addWidget(buttons);auto *apply=buttons->button(QDialogButtonBox::Apply);apply->setObjectName("applyDevfestRoute");
        auto updateApply=[choices,apply]{bool any=false;for(int i=0;i<choices->count();++i)any|=choices->item(i)->checkState()==Qt::Checked;apply->setEnabled(any);};connect(choices,&QListWidget::itemChanged,dialog,[updateApply](QListWidgetItem*){updateApply();});updateApply();
        connect(buttons->button(QDialogButtonBox::Cancel),&QPushButton::clicked,dialog,&QDialog::reject);
        connect(apply,&QPushButton::clicked,dialog,[this,dialog,choices,id=entry->id]{auto settings=scene.dynamic;settings.effect=id;settings.members.clear();settings.playing=true;for(int i=0;i<choices->count();++i)if(choices->item(i)->checkState()==Qt::Checked)settings.members<<choices->item(i)->data(Qt::UserRole).toString();scene.setDynamic(settings);scene.setDynamicTime(0);dialog->accept();showDynamicControls();});
        dialog->show();dialog->raise();
    }
    void filterAnimations(){
        const auto selected=librarySelectionPending?libraryAssignedPattern:animationList->currentItem()?animationList->currentItem()->data(Qt::UserRole).toInt():scene.current()?scene.current()->pattern:0;
        QSignalBlocker block(animationList);animationList->clear();
        const auto category=animationCategory->currentData().toString();
        for(int id=0;id<potatoPatterns().size();++id)if(PotatoAppearance::matches(id,potatoPatterns().at(id),category,animationSearch->text())){
            auto *item=new QListWidgetItem(studioThumbnail(id),potatoPatterns().at(id).section(" · ",0,0),animationList);item->setData(Qt::UserRole,id);item->setData(StudioRoles::Metadata,id>=14?QString("Native animation · %1 s loop").arg(potatoPatternPeriod(id),0,'f',0):id?QString("Native pattern"):QString("Media or alignment grid"));item->setToolTip(potatoPatterns().at(id)+"\nSelect, then Apply to surface. Browsing keeps the current content.");if(id==selected)animationList->setCurrentItem(item);
        }
        if(category=="all"||category=="devfest2026")for(const auto &entry:devfestEntries)if(entry.routed&&QString::fromUtf8(entry.name).contains(animationSearch->text().trimmed(),Qt::CaseInsensitive)){
            const int key=devfestCatalogKey(entry);auto *item=new QListWidgetItem(studioThumbnail(key),QString::fromUtf8(entry.name),animationList);item->setData(Qt::UserRole,key);item->setData(StudioRoles::Metadata,"DevFest · shared panel route");item->setToolTip(QString::fromUtf8(entry.description)+"\nChoose participating panels before applying.");if(key==selected)animationList->setCurrentItem(item);
        }
        if(!animationList->currentItem()&&animationList->count())animationList->setCurrentRow(0);
        browserStatus->setText(animationList->count()?QString("%1 installed").arg(animationList->count()):QString("No results"));
        browserStatus->setToolTip(animationList->count()?QString("%1 installed animations match this search. Select one, then Apply to surface.").arg(animationList->count()):category=="christmas"?QString("No matching Christmas scenes. Try another search. A Christmas Material accent is available in Settings → Appearance."):QString("No matching animations. Try another search or category."));
        syncLibrarySelection();applyAnimation->setEnabled(scene.current()&&animationList->currentItem());applyAnimation->setText(animationList->currentItem()&&animationList->currentItem()->data(Qt::UserRole).toInt()>=1000?"Choose route panels…":"Apply to surface");
    }
    void showAnimationBrowser(bool seasonal=false){
        if(seasonal){animationSearch->clear();animationCategory->setCurrentIndex(animationCategory->findData("halloween"));}
        animationBrowserDialog->show();animationBrowserDialog->raise();animationBrowserDialog->activateWindow();
        QTimer::singleShot(0,this,[this]{animationSearch->setFocus();});
    }
    void connectSelected(){
        if(!scene.current())return;const auto preview=scene.connectionPreview(scene.selected);
        if(preview.isEmpty()){QMessageBox::information(this,"Connect surfaces","No compatible nearby edge was found. Add or move another surface nearby, then try again.");return;}
        const bool fitEdge=fitConnection->isChecked();
        const auto explanation=preview+(fitEdge?"\n\nFit selected edge is enabled: the selected surface may move, rotate and resize. Undo restores its previous mapping.":"\n\nKeep existing mapped positions. Add a logical boundary crossing; no surface is resized or moved.");
        canvas->setProperty("connectionPreview",true);canvas->repaint();
        const auto answer=QMessageBox::question(this,"Preview connection",explanation+"\n\nConnect these surfaces?",QMessageBox::Yes|QMessageBox::Cancel,QMessageBox::Cancel);
        canvas->setProperty("connectionPreview",false);canvas->update();
        if(answer!=QMessageBox::Yes)return;
        QString error;if(!scene.connectNearest(scene.selected,fitEdge,error))QMessageBox::warning(this,"Connection could not be made",error);else statusBar()->showMessage("Surfaces connected. Use Disconnect to remove the link or Undo to restore the prior mapping.",7000);
    }
    MediaSource *selectedMedia(){auto *s=scene.current();return s?scene.source(s->media):nullptr;}
    bool canDiscard(){
        if(!scene.dirty)return true;
        auto answer=QMessageBox::question(this,"Save mapping?","Save your changes before continuing?",QMessageBox::Save|QMessageBox::Discard|QMessageBox::Cancel);
        return answer==QMessageBox::Discard||(answer==QMessageBox::Save&&save(false));
    }
    QString projectFolder() const {return PotatoProjects::directory(potatoInstallRoot());}
    void renameSelected(){auto *s=scene.current();if(!s)return;bool ok=false;const auto name=QInputDialog::getText(this,"Rename surface","Surface name:",QLineEdit::Normal,s->name,&ok);if(ok)scene.renameSurface(scene.selected,name);}
    void deleteSelectedSurface(){
        if(!scene.current())return;
        scene.checkpoint();scene.surfaces.removeAt(scene.selected);
        scene.selected=std::min(scene.selected,int(scene.surfaces.size())-1);scene.touch(true);
    }
    void surfaceMenu(int index,const QPoint &pos){
        if(index<0||index>=scene.surfaces.size())return;scene.select(index);MaterialSurfaceMenu menu(this);
        auto *title=new QWidgetAction(&menu);title->setText(scene.current()->name);title->setObjectName("surfaceMenuTarget");
        auto *targetLabel=new QLabel(scene.current()->name);targetLabel->setObjectName("surfaceMenuTargetLabel");targetLabel->setAccessibleName("Surface: "+scene.current()->name);
        targetLabel->setContentsMargins(17,6,17,7);targetLabel->setStyleSheet(PotatoThemes::active()?QString("background:transparent;color:%1;font:600 13px 'Segoe UI';").arg(PotatoThemes::current().ink.name()):studioClearGlass()?"background:transparent;color:#F7FAFF;font:600 13px 'Segoe UI';":"background:transparent;color:#e4e7ec;font:600 13px 'Segoe UI';");
        title->setDefaultWidget(targetLabel);title->setEnabled(false);menu.addAction(title);
        menu.addAction("Load media…",this,[this]{loadMedia();});
        menu.addAction("Choose animation…",this,[this]{showAnimationBrowser();});
        const auto *s=scene.current();auto *clear=menu.addAction("Clear media — white grid",this,[this]{scene.clearMedia(scene.selected);});clear->setEnabled(s&&(!s->media.isEmpty()||s->pattern));
        menu.addSeparator();menu.addAction("Connect…",this,[this]{showSidebarSection(connectionsSection);connectSelected();});
        auto *disconnect=menu.addAction("Disconnect",this,[this]{scene.disconnectSurface(scene.selected);});disconnect->setEnabled(scene.hasConnections(scene.selected));
        menu.addSeparator();menu.addAction("Rename surface…",this,[this]{renameSelected();});
        menu.addSeparator();auto *remove=menu.addAction("Delete surface",this,[this]{deleteSelectedSurface();});remove->setObjectName("deleteSurfaceAction");
        studioApplyAppearanceIcons(&menu);menu.exec(pos);
    }
    bool prepareRestart(){
        if(output->isVisible()&&QMessageBox::question(this,"Stop projector output?","Stop projector output and continue with the update?",QMessageBox::Yes|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Yes)return false;
        if(!canDiscard())return false;output->hide();updateOutputStatus();return true;
    }
    void rollback(){
        if(PotatoDistribution::isStorePackage()){QMessageBox::information(this,"Store updates","This edition is maintained by Microsoft Store. Use the direct-download edition for retained portable runtimes.");return;}
        const auto root=potatoInstallRoot();if(!QFileInfo::exists(QDir(root).filePath("previous.txt"))){QMessageBox::information(this,"Previous version","There is no previous app version in this folder yet.");return;}
        if(QMessageBox::question(this,"Use previous app version?","Reopen the previous app version? This does not undo edits to saved projects.",QMessageBox::Yes|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Yes||!prepareRestart())return;
        QStringList args{"--rollback","--wait-pid",QString::number(QCoreApplication::applicationPid())};
        if(!scene.projectPath.isEmpty()){
            QFile previous(QDir(root).filePath("previous.txt"));const QString target=previous.open(QIODevice::ReadOnly)?QString::fromUtf8(previous.readAll()).trimmed():QString();
            const auto recovery=potatoRecoveryProject(scene.projectPath,target);
            if(!recovery.isEmpty()){args<<"--project"<<recovery;if(recovery!=scene.projectPath)QMessageBox::information(this,"Compatible project recovery",QString("Version %1 will open this earlier compatible copy:\n%2\n\nYour newer project and its media stay unchanged.").arg(target,QDir::toNativeSeparators(recovery)));}
            else QMessageBox::information(this,"Newer project retained",QString("Version %1 cannot open this project's newer features and no compatible recovery copy was found. It will open an empty workspace. Your saved project, media and recovery files stay unchanged.").arg(target));
        }
        if(!QProcess::startDetached(QDir(root).filePath("PotatoMapper.exe"),args,root)){QMessageBox::warning(this,"Previous version","Could not start the launcher. Open the app through PotatoMapper.exe in the installation folder.");return;}
        setProperty("potatoUpdateExit",true);QCoreApplication::quit();
    }
    void loadMedia(){
        auto files=QFileDialog::getOpenFileNames(this,"Choose images or videos",{},"Media (*.png *.jpg *.jpeg *.bmp *.webp *.mp4 *.mov *.mkv *.avi *.webm);;All files (*)");
        bool first=true;for(const auto &path:files){if(!first||!scene.current())scene.add();scene.assignMedia(scene.selected,path);first=false;}
    }
    void updateDisplays(){
        QSignalBlocker block(displays);displays->clear();displays->addItem("Choose your projector / display…",QString());
        const auto screens=QGuiApplication::screens();int chosen=0,external=0;
        for(int i=0;i<screens.size();i++){
            auto *s=screens[i];const QSize pixels=s->size()*s->devicePixelRatio();QString name=s->model().trimmed();if(name.isEmpty())name=s->name();
            const QString label=QString("Display %1 · %2 · %3 × %4%5").arg(i+1).arg(name).arg(pixels.width()).arg(pixels.height()).arg(s==this->screen()?" (editor screen)":"");
            displays->addItem(label,s->name());if(s->name()==selectedDisplay)chosen=i+1;if(!external&&s!=this->screen())external=i+1;
        }
        if(!chosen&&external)chosen=external;displays->setCurrentIndex(chosen);selectedDisplay=displays->currentData().toString();updateOutputStatus();
    }
    void watchScreen(QScreen *s){
        if(watchedScreens.contains(s))return;watchedScreens.insert(s);
        connect(s,&QScreen::geometryChanged,this,[this,s]{if(output->isVisible()&&activeOutputScreen==s){output->setGeometry(s->geometry());scene.outputSize=s->size()*s->devicePixelRatio();scene.touch();}updateDisplays();});
    }
    void updateOutputStatus(){
        if(!outputInfo)return;const bool live=output->isVisible();startOutputButton->setEnabled(!selectedDisplay.isEmpty());stopOutputButton->setEnabled(live);
        {QSignalBlocker block(blackoutButton);blackoutButton->setChecked(scene.blackout);}
        if(live&&activeOutputScreen){outputInfo->setText(QString("%1 · %2 · %3 × %4 — Esc stops output. B toggles blackout.").arg(scene.blackout?"BLACKOUT":"LIVE").arg(activeOutputScreen->name()).arg(scene.outputSize.width()).arg(scene.outputSize.height()));outputInfo->setStyleSheet(QString("color:%1;font-size:12px;padding:2px;").arg(studioClearGlass()?(scene.blackout?"#FFE1EB":"#BAFFF2"):(scene.blackout?"#ffce85":"#91efd1")));}
        else{
            outputInfo->setStyleSheet(studioClearGlass()?"color:#E5EEFF;font-size:12px;padding:2px;":qApp->property("potatoInterfaceTheme").toString()=="liquidglass1"?"color:#C6D2C9;font-size:12px;padding:2px;":"color:#b5c6d1;font-size:12px;padding:2px;");
            if(QGuiApplication::screens().size()<2)outputInfo->setText("OUTPUT OFF · One display detected. Connect projector → Windows + P → Extend. Choose the projector above.");
            else outputInfo->setText("OUTPUT OFF · Select a projector and Start output. The canvas is an editor preview.");
        }
        outputInfo->setToolTip(outputInfo->text());
        if(PotatoThemes::active())outputInfo->setStyleSheet(QString("color:%1;font-size:12px;padding:2px;").arg((live?PotatoThemes::current().ink:PotatoThemes::current().muted).name()));
    }
    void updateEntranceStatus(){
        if(!entrancePlay)return;
        entrancePlay->setEnabled(std::any_of(scene.surfaces.begin(),scene.surfaces.end(),[](const Surface &s){return s.visible&&s.opacity>0;}));
        entranceSkip->setEnabled(scene.entranceActive);
        const auto label=scene.entranceActive?(scene.blackout?QString("Paused for blackout"):PotatoEntrance::stage(scene.entranceElapsed)):QString("8-second mapping reveal");
        if(entranceInfo->text()!=label)entranceInfo->setText(label);
    }
    void refresh(){
        QSignalBlocker b1(list),b2(visible),b3(locked),b4(subdivisions),b5(fit),b6(mute),b7(patternSpeed),b8(patternSize),b9(patternPause),b10(patternPicker),b11(brightness),b12(opacity),b13(blendPicker),b14(patternDensity),b15(patternFlow),b16(patternAngle),b17(patternPalette),b18(patternEdge),b19(patternReverse);
        const int listScroll=list->verticalScrollBar()->value();const auto previousId=list->currentItem()?list->currentItem()->data(Qt::UserRole).toString():QString();
        QStringList previousOrder,nextOrder;for(int i=0;i<list->count();++i)previousOrder<<list->item(i)->data(Qt::UserRole).toString();
        list->clear();for(const auto &s:scene.surfaces){const auto content=scene.dynamicSurface(s.id)?QString("Dynamic FX · ")+(scene.dynamic.effect==1?"Hot-Ass Potato":"Potato Focus"):s.pattern?QString("Potato FX · ")+potatoPatterns().value(s.pattern):s.media.isEmpty()?QString("White grid"):QFileInfo(s.media).fileName();auto *item=new QListWidgetItem(s.name+"\n"+content+(s.visible?"":" · hidden"),list);item->setData(Qt::UserRole,s.id);nextOrder<<s.id;item->setToolTip(s.name+"\n"+(s.media.isEmpty()?content:s.media));}list->setCurrentRow(scene.selected);
        if(list->currentItem()){if(previousId==list->currentItem()->data(Qt::UserRole).toString()&&previousOrder==nextOrder)list->verticalScrollBar()->setValue(listScroll);else list->scrollToItem(list->currentItem());}
        auto *s=scene.current();clearButton->setEnabled(s&&(!s->media.isEmpty()||s->pattern));visible->setEnabled(s);locked->setEnabled(s);subdivisions->setEnabled(s&&!s->locked);fit->setEnabled(s);
        if(s&&(librarySurfaceUid!=s->routeUid||libraryAssignedPattern!=s->pattern)){librarySurfaceUid=s->routeUid;libraryAssignedPattern=s->pattern;librarySelectionPending=true;syncLibrarySelection();}
        {QSignalBlocker speedBlock(actorSpeed),sizeBlock(actorSize);actorSpeed->setValue(scene.actorSpeed);actorSize->setValue(scene.actorSize);}
        actorPause->setText(scene.actorsPlaying?"Pause":"Play");
        {QSignalBlocker tieBlock(tieConnections),actorBlock(boundaryActors),wizardBlock(wizardActors);connectionInfo->setText(s?scene.connectionDescription(scene.selected):"Select a surface to see its connections.");tieConnections->setChecked(s&&scene.connectionsTied(scene.selected));boundaryActors->setChecked(scene.boundaryActorsEnabled());wizardActors->setChecked(scene.wizardActorsEnabled());}
        connectButton->setEnabled(s&&scene.surfaces.size()>1);disconnectButton->setEnabled(s&&scene.hasConnections(scene.selected));tieConnections->setEnabled(s&&scene.hasConnections(scene.selected));fitConnection->setEnabled(s&&!s->locked);if(s&&s->locked)fitConnection->setChecked(false);applyAnimation->setEnabled(s&&animationList->currentItem());
        patternPicker->setEnabled(s);if(s&&s->pattern&&patternPicker->currentData().toInt()!=s->pattern)fxSection->heading->setChecked(true);patternPicker->setCurrentIndex(patternPicker->findData(s?s->pattern:0));patternControls->setVisible(s&&s->pattern);
        brightness->setEnabled(s);opacity->setEnabled(s);blendPicker->setEnabled(s);blendPicker->setCurrentIndex(s?s->blend:0);patternSizeLabel->setText(potatoPatternSizeLabel(s?s->pattern:0));resetAppearance->setEnabled(s&&(s->brightness!=100||s->opacity!=100||s->blend));
        const QSignalBlocker blockSubjectOnly(subjectOnly);
        subjectOnly->setVisible(s && hasChristmasScenery(s->pattern));
        subjectOnly->setChecked(s && s->subjectOnly);
        flightHint->setVisible(s && s->pattern==sleighFlightPattern);
        devfestTitle->setVisible(s&&s->pattern==28);if(s&&!devfestTitle->hasFocus()){const QSignalBlocker blockTitle(devfestTitle);devfestTitle->setText(s->devfestTitle);}
        if(auto *patternForm=patternDensity->parentWidget()->findChild<QFormLayout*>()){
            if(auto *label=qobject_cast<QLabel*>(patternForm->labelForField(patternDensity)))label->setText(s&&s->pattern==17?"Ghost count":potatoPatternDensityLabel(s?s->pattern:0));
            if(auto *label=qobject_cast<QLabel*>(patternForm->labelForField(patternFlow)))label->setText(s&&s->pattern==17?"Flutter":potatoPatternFlowLabel(s?s->pattern:0));
        }
        patternDensity->setToolTip(s&&s->pattern==17?"Ghost count control: larger values add followers (two to four ghosts).":"Amount of detail or elements in this scene.");
        patternFlow->setToolTip(s&&s->pattern==17?"Flutter and expressive movement. Basic walking continues at 0%.":"Amount of variation or expressive movement in this scene.");
        brightness->setValue(s?s->brightness:100);opacity->setValue(s?s->opacity:100);brightnessValue->setText(QString::number(brightness->value())+" %");opacityValue->setText(QString::number(opacity->value())+" %");
        if(s){patternDensity->setValue(s->fx.density);patternFlow->setValue(s->fx.flow);patternAngle->setValue(s->fx.angle);patternPalette->setCurrentIndex(s->fx.palette);patternEdge->setValue(s->fx.edge);patternReverse->setChecked(s->fx.reverse);}
        const bool flowing=s&&s->pattern>=5;patternFlow->setEnabled(flowing);patternReverse->setEnabled(s&&s->pattern);patternDensity->setEnabled(s&&s->pattern);
        if(s){patternSpeed->setValue(s->patternSpeed);patternSize->setValue(s->patternSize);patternPause->setChecked(!s->patternPlaying);visible->setChecked(s->visible);locked->setChecked(s->locked);subdivisions->setValue(s->cells);subdivisions->setSuffix(" × "+QString::number(s->cells)+" cells");fit->setCurrentIndex(s->fit);fit->setEnabled(!s->pattern&&!s->media.isEmpty());mediaLabel->setFullText(s->pattern?potatoPatterns().value(s->pattern)+" · Potato FX":s->media.isEmpty()?"White grid — drop media here":QFileInfo(s->media).fileName(),s->media);auto *m=scene.source(s->media);videoControls->setVisible(m->player&&!s->pattern);mute->setEnabled(m->audio);mute->setChecked(!m->audio||m->audio->isMuted());}
        else {mediaLabel->setFullText("Add a surface to begin");mute->setEnabled(false);videoControls->hide();}
        setWindowTitle("Potato Mapper"+(scene.projectPath.isEmpty()?QString():" — "+QFileInfo(scene.projectPath).fileName())+" [*]");setWindowModified(scene.dirty);
    }
};

static void logMessage(QtMsgType,const QMessageLogContext &,const QString &message){
    const auto logRoot=PotatoDistribution::isStorePackage()?QStandardPaths::writableLocation(QStandardPaths::CacheLocation):potatoInstallRoot();QDir().mkpath(logRoot);QFile log(logRoot+"/mapper.log");if(log.open(QIODevice::WriteOnly|QIODevice::Append|QIODevice::Text)){QTextStream out(&log);out<<message<<Qt::endl;}
}
int main(int argc,char **argv){
    QSurfaceFormat format;format.setVersion(3,3);format.setProfile(QSurfaceFormat::CoreProfile);format.setSwapInterval(1);format.setDepthBufferSize(0);format.setStencilBufferSize(8);QSurfaceFormat::setDefaultFormat(format);
    QApplication app(argc,argv);app.setApplicationName("Potato Mapper");app.setOrganizationName("PotatoMapper");app.setApplicationVersion(POTATO_VERSION);app.setWindowIcon(QIcon(":/assets/potato-mapper.png"));
    qInstallMessageHandler(logMessage);app.setStyle("Fusion");
    QSettings appearanceSettings;auto appearance=PotatoAppearance::readPreferences(appearanceSettings);
    const auto startupArgs=app.arguments();const int themeArgument=startupArgs.indexOf("--interface-theme");
    if(themeArgument>=0&&themeArgument+1<startupArgs.size())appearance.interfaceTheme=PotatoAppearance::interfaceThemeId(startupArgs[themeArgument+1]);
    app.setProperty("potatoLumenWindowsFrost",PotatoAppearance::readLumenWindowsFrost(appearanceSettings));
    app.setProperty("potatoReducedMotion",appearanceSettings.value("ui/reducedMotion",false).toBool());
    app.setProperty("potatoReducedTransparency",appearanceSettings.value("ui/reducedTransparency",false).toBool());
    app.setProperty("potatoIncreasedContrast",appearanceSettings.value("ui/increasedContrast",false).toBool());
    PotatoAmbientControls::publish(PotatoAppearance::readAmbientPreferences(appearanceSettings));
    app.setProperty("potatoInterfaceTheme",appearance.interfaceTheme);app.setProperty("potatoTheme",appearance.accent);app.setStyleSheet(potatoStyle(appearance.accent,appearance.interfaceTheme));
    auto args=app.arguments();const bool diagnostic=std::any_of(args.begin(),args.end(),[](const QString &a){return a.startsWith("--smoke")||a.startsWith("--test-")||a=="--profile-media"||a=="--profile-fx"||a=="--check-project"||a=="--seasonal-check";});
    if(args.contains("--check-project")){const int i=args.indexOf("--check-project");Scene scene;QString error;const bool ok=i+1<args.size()&&scene.load(args[i+1],error);qInfo()<<"PROJECT LOAD"<<ok<<"surfaces"<<scene.surfaces.size()<<error;return ok?0:2;}
    QString maintenanceNotice;
    std::unique_ptr<QLockFile> runtimeLock;
    if(!diagnostic&&!PotatoDistribution::isStorePackage()&&QFileInfo::exists(QDir(potatoInstallRoot()).filePath("installation.txt"))){runtimeLock=std::make_unique<QLockFile>(QDir(potatoInstallRoot()).filePath(".potato-runtime.lock"));runtimeLock->setStaleLockTime(0);if(!runtimeLock->tryLock()){QMessageBox::information(nullptr,"Potato Mapper","Potato Mapper is already open in this installation. Switch to its window to continue.");return 0;}}
    if(!diagnostic&&!PotatoDistribution::isStorePackage()){
        QString error;PotatoProjects::organizeLegacy(potatoInstallRoot(),error);if(!error.isEmpty())maintenanceNotice="Project organization: "+error;
        if(!requestPotatoLauncherRefresh(potatoInstallRoot(),&error))maintenanceNotice+="\n"+error;
        QFile refreshReport(QDir(potatoInstallRoot()).filePath(".maintenance/launcher-refresh-error.txt"));if(refreshReport.open(QIODevice::ReadOnly))maintenanceNotice+="\n"+QString::fromUtf8(refreshReport.readAll());
    }
    if(args.contains("--test-splash")){
        auto *splash=potatoSplash();splash->show();QTimer::singleShot(250,splash,[&app,args,splash]{
            auto frame=splash->grab();bool ok=!frame.isNull()&&splash->isVisible();
            if(auto *screen=splash->screen())ok=ok&&(splash->geometry().center()-screen->availableGeometry().center()).manhattanLength()<=2;
            int i=args.indexOf("--snapshot");if(i>=0&&i+1<args.size())ok=ok&&frame.save(args[i+1]);
            qInfo()<<"SPLASH CHECK"<<ok<<"DPI scale"<<splash->devicePixelRatioF();app.exit(ok?0:2);
        });return app.exec();
    }
    QSplashScreen *splash=nullptr;if(!diagnostic&&!args.contains("--no-splash")){splash=potatoSplash();splash->show();app.processEvents();}
    MainWindow window;window.smoke=qEnvironmentVariableIsSet("POTATO_VERIFICATION_SESSION");window.show();
    if(!maintenanceNotice.trimmed().isEmpty())QTimer::singleShot(1500,&window,[&window,maintenanceNotice]{window.statusBar()->showMessage(maintenanceNotice.trimmed(),30000);});
    if(splash)QTimer::singleShot(args.contains("--preview-splash")?10000:1100,&window,[splash,&window]{splash->finish(&window);splash->deleteLater();});
    const int projectArgument=args.indexOf("--project");
    if(projectArgument>=0&&projectArgument+1<args.size())window.openProject(args[projectArgument+1],false);
    else if(!diagnostic)for(int i=1;i<args.size();++i)if(args[i].endsWith(".pmap",Qt::CaseInsensitive)||args[i].endsWith(".hmap",Qt::CaseInsensitive)){window.openProject(args[i],false);break;}
    const int mediaArgument=args.indexOf("--media");
    if(mediaArgument>=0&&mediaArgument+1<args.size())window.scene.assignMedia(0,args[mediaArgument+1]);
    if(args.contains("--smoke-dynamic"))runDynamicChecks(window,app,args);
    if(args.contains("--smoke-entrance"))runEntranceChecks(window,app,args);
    if(args.contains("--test-dynamic-motion"))runDynamicChecks(window,app,args);
    if(args.contains("--smoke-fx")){window.smoke=true;runFxChecks(window,app,args);}
    if(args.contains("--smoke-harvest")||args.contains("--test-harvest-motion")){window.smoke=true;runHarvestChecks(window,app,args);}
    if(args.contains("--smoke-fall")||args.contains("--test-fall-motion")){window.smoke=true;runFallChecks(window,app,args);}
    if(args.contains("--profile-fx")){window.smoke=true;profileFx(window,app,args);}
    if(args.contains("--test-fx-motion")){window.smoke=true;const int i=args.indexOf("--frames"),batch=args.indexOf("--first-pattern");renderFxMotion(window,app,i>=0&&i+1<args.size()?args[i+1]:QString(),batch>=0&&batch+1<args.size()?args[batch+1].toInt():5);}
    if(args.contains("--smoke-appearance")){window.smoke=true;runAppearanceChecks(window,app,args);}
    if(args.contains("--smoke-themes")){window.smoke=true;runAppearanceThemeChecks(window,app,args);}
    if(args.contains("--smoke-studio-themes")){window.smoke=true;runStudioThemesChecks(window,app,args);}
    if(args.contains("--smoke-ambient")){window.smoke=true;runAmbientGlassChecks(window,app,args);}
    if(args.contains("--smoke-connections")){window.smoke=true;runConnectionActorChecks(window,app,args);}
    if(args.contains("--smoke-studio")){window.smoke=true;runStudioChecks(window,app,args);}
    if(args.contains("--smoke-material")){window.smoke=true;runMaterialUiCheck(window,app,args);}
    if(args.contains("--seasonal-check")){window.smoke=true;runSeasonalChecks(window,app,args);}
    if(args.contains("--test-christmas")){window.smoke=true;runChristmasChecks(window,app,args);}
    if(args.contains("--test-cutouts")){window.smoke=true;runCutoutChecks(window,app,args);}
    if(args.contains("--test-devfest")){window.smoke=true;runDevfestChecks(window,app,args);}
    if(args.contains("--test-restart")){
        window.smoke=true;QTimer::singleShot(300,&window,[&window,&app]{
            auto answer=[](QMessageBox::StandardButton choice){QTimer::singleShot(0,[choice]{for(auto *w:QApplication::topLevelWidgets())if(auto *box=qobject_cast<QMessageBox*>(w))if(auto *b=box->button(choice))b->click();});};
            window.scene.dirty=true;const auto before=window.scene.json();answer(QMessageBox::Cancel);
            const bool cancelled=!window.prepareRestart()&&window.scene.dirty&&window.scene.json()==before;
            window.output->resize(320,180);window.output->show();answer(QMessageBox::Cancel);
            const bool projecting=!window.prepareRestart()&&window.output->isVisible();
            QTemporaryDir temp;window.scene.projectPath=temp.filePath("saved.pmap");window.output->hide();answer(QMessageBox::Save);
            const bool saved=window.prepareRestart()&&!window.scene.dirty&&QFileInfo::exists(window.scene.projectPath);
            qInfo()<<"RESTART CHECK unsaved cancel"<<cancelled<<"active output cancel"<<projecting<<"save before restart"<<saved;app.exit(cancelled&&projecting&&saved?0:2);
        });
    }
    if(args.contains("--smoke-clear")){
        window.smoke=true;QTimer::singleShot(650,&window,[&window,&app]{
            QTemporaryDir temp;QImage image(64,64,QImage::Format_RGBA8888);image.fill(Qt::blue);const auto media=temp.filePath("clip.png");image.save(media);
            window.scene.assignMedia(0,media);window.scene.surfaces[0].mesh[4]=QPointF(.55,.45);window.scene.add();window.scene.surfaces[1].pattern=1;window.scene.select(0);
            const auto before=window.scene.json();auto *button=window.findChild<QPushButton*>("clearMediaButton");bool ok=button&&button->isEnabled();if(button)button->click();
            auto cleared=window.scene.json();ok=ok&&window.scene.surfaces[0].media.isEmpty()&&window.scene.surfaces[0].pattern==0&&window.scene.surfaces[0].mesh[4]==QPointF(.55,.45)&&window.scene.surfaces[1].pattern==1;
            window.scene.undo();ok=ok&&before==window.scene.json();window.scene.redo();ok=ok&&cleared==window.scene.json();
            QString error;ok=ok&&window.scene.save(temp.filePath("cleared.pmap"),error)&&window.scene.load(temp.filePath("cleared.pmap"),error)&&cleared==window.scene.json()&&QFileInfo::exists(media);
            window.scene.clearMedia(1);ok=ok&&!window.scene.surfaces[1].pattern;window.scene.undo();ok=ok&&window.scene.surfaces[1].pattern==1;
            qInfo()<<"CLEAR CHECK"<<ok<<error;app.exit(ok?0:2);
        });
    }
    if(args.contains("--profile-media")){
        window.smoke=true;window.scene.newProject();
        for(int i=args.indexOf("--profile-media")+1;i<args.size();++i){if(i>args.indexOf("--profile-media")+1)window.scene.add();window.scene.assignMedia(window.scene.selected,args[i]);}
        window.output->resize(1280,720);window.output->show();
        QTimer::singleShot(3000,&window,[&window,&app]{
            auto elapsed=std::make_shared<QElapsedTimer>();elapsed->start();
            QVector<quint64> frames;QVector<qint64> costs;
            for(const auto &s:window.scene.surfaces){auto *m=window.scene.source(s.media);frames<<m->revision;costs<<m->conversionNs;}
            const auto paints=window.output->paintedFrames;
            QTimer::singleShot(6000,&window,[&window,&app,elapsed,frames,costs,paints]{
                const double seconds=elapsed->elapsed()/1000.0;bool ok=window.output->graphicsReady;
                for(int i=0;i<frames.size();++i){auto *m=window.scene.source(window.scene.surfaces[i].media);const auto n=m->revision-frames[i];qInfo()<<"PROFILE clip"<<i<<"fps"<<n/seconds<<"frame preparation ms/frame"<<(n?(m->conversionNs-costs[i])/1e6/n:0)<<"size"<<m->frameSize();ok=ok&&n>0;}
                qInfo()<<"PROFILE output fps"<<(window.output->paintedFrames-paints)/seconds<<"seconds"<<seconds;app.exit(ok?0:2);
            });
        });
    }
    if(args.contains("--smoke-video-colour")){
        window.smoke=true;window.scene.newProject();
        window.scene.surfaces[0].corners={QPointF(0,0),QPointF(1,0),QPointF(1,1),QPointF(0,1)};
        window.output->resize(640,360);window.output->show();
        QTimer::singleShot(500,&window,[&window,&app]{
            auto *source=window.scene.source("");bool ok=true;
            auto check=[&](const QVideoFrame &frame,bool native){
                const auto reference=frame.toImage();source->presentFrame(frame);
                const auto rendered=window.output->grabFramebuffer();
                const auto expected=reference.pixelColor(reference.width()/2,reference.height()/2),actual=rendered.pixelColor(rendered.width()/2,rendered.height()/2);
                const int difference=std::max({std::abs(expected.red()-actual.red()),std::abs(expected.green()-actual.green()),std::abs(expected.blue()-actual.blue())});
                const bool pass=source->mappedVideo.isValid()==native&&difference<=5;ok=ok&&pass;
                qInfo()<<"VIDEO COLOUR"<<pass<<"native"<<native<<"channel error"<<difference<<"expected"<<expected<<"actual"<<actual;
            };
            for(auto space:{QVideoFrameFormat::ColorSpace_BT601,QVideoFrameFormat::ColorSpace_BT709})for(auto range:{QVideoFrameFormat::ColorRange_Video,QVideoFrameFormat::ColorRange_Full}){
                QVideoFrameFormat format(QSize(66,34),QVideoFrameFormat::Format_NV12);format.setColorSpace(space);format.setColorRange(range);
                QVideoFrame frame(format);if(!frame.map(QVideoFrame::WriteOnly)){ok=false;continue;}
                for(int y=0;y<34;y++)std::fill_n(frame.bits(0)+y*frame.bytesPerLine(0),66,uchar(110));
                for(int y=0;y<17;y++)for(int x=0;x<33;x++){auto *uv=frame.bits(1)+y*frame.bytesPerLine(1)+x*2;uv[0]=90;uv[1]=190;}
                frame.unmap();check(frame,space==QVideoFrameFormat::ColorSpace_BT709||range!=QVideoFrameFormat::ColorRange_Full);
            }
            QImage image(66,34,QImage::Format_RGBA8888);image.fill(QColor(30,180,80));check(QVideoFrame(image),false);
            app.exit(ok?0:2);
        });
    }
    if(args.contains("--smoke-dots")){
        window.smoke=true;auto &s=window.scene.surfaces[0];s.pattern=1;s.patternSpeed=140;s.patternSize=24;window.scene.touch(true);
        window.output->resize(640,360);window.output->show();
        QTimer::singleShot(500,&window,[&window,&app]{
            const auto editorBefore=window.canvas->grabFramebuffer(),outputBefore=window.output->grabFramebuffer();
            const double phaseBefore=window.scene.surfaces[0].patternPhase;
            QTimer::singleShot(400,&window,[&window,&app,editorBefore,outputBefore,phaseBefore]{
                auto &s=window.scene.surfaces[0];
                const bool moving=window.canvas->graphicsReady&&window.output->graphicsReady&&!editorBefore.isNull()&&!outputBefore.isNull()&&s.patternPhase>phaseBefore&&window.canvas->grabFramebuffer()!=editorBefore&&window.output->grabFramebuffer()!=outputBefore;
                s.patternPlaying=false;const double frozenPhase=s.patternPhase;
                const auto frozenFrame=window.output->grabFramebuffer();
                QTimer::singleShot(250,&window,[&window,&app,moving,frozenPhase,frozenFrame]{
                    const bool paused=window.scene.surfaces[0].patternPhase==frozenPhase&&window.output->grabFramebuffer()==frozenFrame;
                    QTemporaryDir temp;QString error;const auto before=window.scene.json();
                    const bool saved=window.scene.save(temp.filePath("dots.pmap"),error)&&window.scene.load(temp.filePath("dots.pmap"),error)&&window.scene.json()==before;
                    qInfo()<<"DOTS CHECK: animated editor and output"<<moving<<"pause"<<paused<<"saved settings"<<saved<<error;
                    app.exit(moving&&paused&&saved?0:2);
                });
            });
        });
    }
    if(args.contains("--smoke")){
        window.smoke=true;
        window.output->resize(640,360);window.output->show();
        QTimer::singleShot(3000,&window,[&window,&app]{
            bool ok=window.canvas->graphicsReady;QStringList failures;
            if(!ok)failures<<"editor GL";
            const auto oldCorner=window.scene.surfaces[0].corners[1];const auto area=window.canvas->canvasRect();
            const QPointF press(area.x()+area.width()*oldCorner.x(),area.y()+area.height()*oldCorner.y()),release=press+QPointF(30,20);
            auto event=[&](QEvent::Type type,QPointF pos,Qt::MouseButton button,Qt::MouseButtons buttons){QMouseEvent e(type,pos,window.canvas->mapToGlobal(pos),button,buttons,Qt::NoModifier);QApplication::sendEvent(window.canvas,&e);};
            event(QEvent::MouseButtonPress,press,Qt::LeftButton,Qt::LeftButton);event(QEvent::MouseMove,release,Qt::NoButton,Qt::LeftButton);event(QEvent::MouseButtonRelease,release,Qt::LeftButton,Qt::NoButton);
            auto &surface=window.scene.surfaces[0];if(surface.corners[1]==oldCorner)failures<<"corner drag";ok=ok&&surface.corners[1]!=oldCorner;
            // Normalize only this disposable diagnostic to a 3x3 point grid:
            // index 4 is then the center for every loaded project mesh size.
            surface.subdivide(2);
            surface.mesh[4]=QPointF(.56,.42);ok=ok&&surface.valid();window.canvas->meshMode=true;window.canvas->repaint();
            if(app.arguments().contains("--media")){auto *source=window.scene.source(surface.media);ok=ok&&(!source->player||source->revision>2);qInfo()<<"MEDIA frames"<<source->revision<<"size"<<source->frameSize();}
            QTemporaryDir temp;QString error;const auto before=window.scene.json();
            const bool roundtrip=window.scene.save(temp.filePath("roundtrip.hmap"),error)&&window.scene.load(temp.filePath("roundtrip.hmap"),error)&&before==window.scene.json();if(!roundtrip)failures<<"project roundtrip";ok=ok&&roundtrip;
            auto shot=window.canvas->grabFramebuffer();auto rect=window.canvas->canvasRect();const double dpi=window.canvas->devicePixelRatioF();
            const QRect content=QRect(qRound(rect.x()*dpi),qRound(rect.y()*dpi),qRound(rect.width()*dpi),qRound(rect.height()*dpi)).intersected(shot.rect()).adjusted(3,3,-3,-3);
            int litPixels=0;for(int y=content.top();y<content.bottom();y+=3)for(int x=content.left();x<content.right();x+=3)if(shot.pixelColor(x,y).green()>35)++litPixels;
            const bool rendered=!shot.isNull()&&(app.arguments().contains("--media")||litPixels>30);if(!rendered)failures<<"rendered content";ok=ok&&rendered;
            window.output->repaint();auto projected=window.output->grabFramebuffer();if(!window.output->graphicsReady||projected.isNull())failures<<"output GL";ok=ok&&window.output->graphicsReady&&!projected.isNull();
            auto args=app.arguments();int i=args.indexOf("--snapshot");if(i>=0&&i+1<args.size())window.grab().save(args[i+1]);
            qInfo().noquote()<<"SMOKE"<<(ok?"PASS":"FAIL")<<window.canvas->graphicsDescription<<error<<failures.join(", ");
            app.exit(ok?0:2);
        });
    }
    return app.exec();
}
