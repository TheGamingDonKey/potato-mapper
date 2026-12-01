#pragma once
#include "cutout-check.h"
#include "../src/devfest-route.h"
#include "../src/project-recovery.h"
#include <QCryptographicHash>
#include <QDateTime>
#include <QDialog>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QLineEdit>
#include <QListWidget>
#include <QMap>
#include <QMenu>
#include <QMimeData>
#include <QPainterPathStroker>
#include <QPushButton>
#include <QToolBar>
#include <QToolButton>

namespace PotatoDevfestCheck {
using PotatoCutoutCheck::brightest;
using PotatoCutoutCheck::coverage;
using PotatoCutoutCheck::distance;
using PotatoCutoutCheck::panel;
using PotatoCutoutCheck::projection;

inline QByteArray bytes(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}
inline double difference(const QImage &a, const QImage &b) {
    if (a.isNull() || a.size() != b.size()) return 255;
    double total = 0;
    for (int y = 0; y < a.height(); ++y)
        for (int x = 0; x < a.width(); ++x) total += distance(a.pixel(x,y), b.pixel(x,y));
    return total / (a.width() * a.height());
}
inline QPainterPath outline(const Surface &surface) {
    QPolygonF boundary;
    const auto transform = surface.transform();
    const int steps = std::max(1, surface.cells);
    for (int edge = 0; edge < 4; ++edge) for (int i = 0; i < steps; ++i) {
        const double t = double(i) / steps;
        const QPointF uv = edge == 0 ? QPointF(t,0) : edge == 1 ? QPointF(1,t)
                         : edge == 2 ? QPointF(1-t,1) : QPointF(0,1-t);
        boundary << transform.map(surface.sample(uv.x(), uv.y()));
    }
    QPainterPath path; path.addPolygon(boundary); path.closeSubpath(); return path;
}
inline int litInside(const QImage &image, const QPainterPath &normalized) {
    const auto path = QTransform::fromScale(image.width(), image.height()).map(normalized);
    int lit = 0;
    for (int y = 0; y < image.height(); ++y) for (int x = 0; x < image.width(); ++x)
        if (path.contains(QPointF(x+.5,y+.5)) && brightest(image.pixel(x,y)) > 30) ++lit;
    return lit;
}
inline bool blackOutside(const QImage &image, const QPainterPath &normalized) {
    if (image.isNull()) return false;
    const auto path = QTransform::fromScale(image.width(), image.height()).map(normalized);
    // Ignore a three-pixel boundary band: framebuffer downsampling and stroke
    // antialiasing must not be mistaken for illumination in a physical gap.
    QPainterPathStroker stroker; stroker.setWidth(6);
    const auto expanded = path.united(stroker.createStroke(path));
    int checked = 0;
    for (int y = 0; y < image.height(); ++y) for (int x = 0; x < image.width(); ++x)
        if (!expanded.contains(QPointF(x+.5,y+.5))) {
            ++checked;
            if (brightest(image.pixel(x,y)) != 0) return false;
        }
    return checked > image.width() * image.height() / 4;
}
inline bool underlayHeld(const QImage &solo, const QImage &layered,
                         const QPainterPath &normalized, QRgb colour) {
    if (solo.isNull() || solo.size() != layered.size()) return false;
    const auto path = QTransform::fromScale(solo.width(), solo.height()).map(normalized);
    QPainterPathStroker stroker; stroker.setWidth(6);
    const auto interior = path.subtracted(stroker.createStroke(path));
    int dark = 0, restored = 0, lit = 0, drawn = 0;
    for (int y = 0; y < solo.height(); ++y) for (int x = 0; x < solo.width(); ++x) {
        if (!interior.contains(QPointF(x+.5,y+.5))) continue;
        const auto a = solo.pixel(x,y), b = layered.pixel(x,y);
        if (brightest(a) <= 3) { ++dark; if (distance(b,colour) <= 5) ++restored; }
        if (brightest(a) > 40) { ++lit; if (distance(b,colour) > 16) ++drawn; }
    }
    return dark > 50 && restored > .94 * dark && lit > 10 && drawn > .6 * lit;
}
inline bool reachable(const QList<QAction*> &actions, const QAction *wanted) {
    for (auto *action : actions) {
        if (action == wanted) return true;
        if (action->menu() && reachable(action->menu()->actions(), wanted)) return true;
    }
    return false;
}
inline QVector<Surface> routePanels(const QString &media) {
    QVector<Surface> result;
    const QPolygonF corners[] = {
        {{.04,.45},{.28,.40},{.30,.92},{.05,.95}},
        {{.39,.06},{.58,.11},{.56,.43},{.38,.40}},
        {{.70,.31},{.93,.40},{.91,.86},{.72,.90}}
    };
    for (int i = 0; i < 3; ++i) {
        auto surface = panel(0);
        surface.id = QString("devfest-surface-%1").arg(i);
        surface.routeUid = QString("devfest-route-%1").arg(i);
        surface.name = QString("DevFest panel %1").arg(i+1);
        surface.media = media; surface.corners = corners[i]; surface.subdivide(3);
        surface.mesh[5] += QPointF(.025,-.018);
        surface.mesh[1] += QPointF(0,.035); // The actual mesh boundary is concave.
        result << surface;
    }
    return result;
}
inline QStringList identities(const QVector<Surface> &surfaces) {
    QStringList result; for (const auto &surface : surfaces) result << surface.routeUid; return result;
}
inline QStringList activeIdentities(const Scene &scene) {
    QStringList result; for (const auto &surface : scene.dynamicSurfaces) result << surface.id; return result;
}
inline double routePeriod(const Scene &scene) {
    return PotatoDynamic::DevFest::makeRoute(scene.dynamic, scene.dynamicSurfaces).period;
}
}

// Native rendering only: model/route/board unit tests own their exhaustive cases.
// Capture one loop per invocation; 640x360 PNGs and 4fps are the small defaults.
template<class Window> void runDevfestChecks(Window &window, QApplication &app, const QStringList &args) {
    window.output->resize(960,540); window.output->show();
    QTimer::singleShot(650, &window, [&window,&app,args] {
        using namespace PotatoDevfestCheck;
        QStringList failures;
        int checks = 0;
        auto require = [&](bool pass, const QString &label) { ++checks; if (!pass) failures << label; };
        auto finish = [&] {
            qInfo().noquote() << "DEVFEST CHECK" << (failures.isEmpty()?"PASS":"FAIL")
                              << checks << "checks" << failures.join("; ");
            app.exit(failures.isEmpty()?0:2);
        };
        auto option = [&](const QString &name, const QString &fallback = QString()) {
            const int pos = args.indexOf(name);
            if (pos < 0) return fallback;
            if (pos+1 < args.size() && !args[pos+1].startsWith("--")) return args[pos+1];
            require(false,name+" needs a value"); return QString();
        };
        const QString still = option("--devfest-still"), frames = option("--devfest-frames");
        const QString upgrade = option("--devfest-upgrade-fixture");
        bool parsed = false;
        const int film = option("--devfest-effect","3").toInt(&parsed);
        require(parsed && (isDevfestRoute(film)||isDevfestPattern(film)),"capture ID is 3..7 or 28..32");
        const int fps = option("--devfest-fps","4").toInt(&parsed);
        require(parsed && fps >= 1 && fps <= 24,"capture fps is 1..24");
        require(frames.isEmpty() || args.contains("--devfest-effect"),"motion capture explicitly selects one scene");
        QTemporaryDir temp;
        require(temp.isValid(),"temporary synthetic media directory");
        require(window.output->graphicsReady && window.output->graphicsError.isEmpty(),"output shader: "+window.output->graphicsError);
        require(window.canvas->graphicsReady && window.canvas->graphicsError.isEmpty(),"editor shader: "+window.canvas->graphicsError);
        auto *menu = window.template findChild<QMenu*>("devfestMenu");
        auto *picker = window.template findChild<QComboBox*>("animationPicker");
        auto *effect = window.template findChild<QComboBox*>("dynamicEffect");
        auto *members = window.template findChild<QListWidget*>("dynamicMembers");
        auto *pause = window.template findChild<QCheckBox*>("dynamicPause");
        auto *reverse = window.template findChild<QCheckBox*>("dynamicReverse");
        auto *size = window.template findChild<QSpinBox*>("dynamicActorSize");
        auto *brightness = window.template findChild<QSpinBox*>("dynamicBrightness");
        auto *gap = window.template findChild<QSpinBox*>("dynamicGapSpeed");
        auto *up = window.template findChild<QPushButton*>("routeMoveUp");
        auto *down = window.template findChild<QPushButton*>("routeMoveDown");
        auto *nearest = window.template findChild<QPushButton*>("routeAutoNearest");
        auto *title = window.template findChild<QLineEdit*>("devfestTitle");
        require(menu && picker && effect && members && pause && reverse && size && brightness && gap
                && up && down && nearest && title,"native menu, route, title and playback controls exist");
        if (!failures.isEmpty()) { finish(); return; }
        auto *toolbar = window.template findChild<QToolBar*>("projectToolbar");
        auto *fxAction = window.template findChild<QAction*>("openPotatoFx");
        auto *fxButton = toolbar && fxAction ? qobject_cast<QToolButton*>(toolbar->widgetForAction(fxAction)) : nullptr;
        require(fxButton && fxButton->defaultAction() == fxAction
                && fxButton->popupMode() == QToolButton::MenuButtonPopup && fxButton->menu()
                && reachable(fxButton->menu()->actions(),menu->menuAction()),
                "DevFest collection is reachable through the existing Potato FX split-button menu");

        auto &scene = window.scene;
        auto install = [&](const QVector<Surface> &surfaces) {
            scene.newProject(); scene.outputSize = {960,540}; scene.skipEntrance();
            scene.surfaces = surfaces; scene.selected = -1; scene.touch(true);
        };
        auto frame = [&] { return projection(*window.output); };
        auto seek = [&](double seconds) {
            for (auto &surface : scene.surfaces) surface.patternPhase = seconds;
            scene.setDynamicTime(seconds);
        };
        auto tick = [] { QEventLoop beat; QTimer::singleShot(180,&beat,&QEventLoop::quit); beat.exec(); };
        const auto blackPath = temp.filePath("black.png"), bluePath = temp.filePath("blue.png");
        QImage texture(16,16,QImage::Format_RGB32); texture.fill(Qt::black);
        require(texture.save(blackPath),"write black base media");
        texture.fill(QColor(31,151,209)); require(texture.save(bluePath),"write coloured base media");
        Surface backing = panel(0); backing.media = bluePath;
        install({backing}); const auto blue = frame();
        require(!blue.isNull() && distance(blue.pixel(160,90),texture.pixel(0,0)) <= 5,"coloured lower layer renders its actual PNG");
        if (!failures.isEmpty()) { finish(); return; }
        const QRgb baseColour = blue.pixel(160,90);
        QMap<int,double> cover;

        for (int id = 28; id <= 32; ++id) {
            const QString label = QString("panel %1: ").arg(id);
            const auto *entry = devfestEntry(id,false);
            auto *action = window.template findChild<QAction*>(QString("devfestPattern%1").arg(id));
            require(action && reachable(menu->actions(),action),label+"native collection action");
            require(entry && picker->findData(id) >= 0,label+"stable picker/registry entry");
            if (!entry || !action) continue;
            install({panel(0)}); scene.select(0); action->trigger();
            require(scene.surfaces[0].pattern == id && scene.surfaces[0].patternSize == potatoPatternDefaultSize(id)
                    && scene.surfaces[0].fx.density == potatoPatternDensity(id)
                    && scene.surfaces[0].fx.flow == potatoPatternDefaultFlow(id),label+"menu applies registry defaults");
            scene.surfaces[0].patternPlaying = false;
            QImage best, first;
            int bestLit = -1; double motion = 0;
            for (int i = 0; i < 8; ++i) {
                const double time = entry->seconds * (i+.37)/8;
                seek(time); const auto image = frame();
                if (i == 0) first = image;
                motion = std::max(motion,difference(first,image));
                const int lit = coverage(image).lit;
                if (lit > bestLit) { bestLit = lit; best = image; cover[id] = time; }
            }
            const auto stats = coverage(best); const int pixels = best.width()*best.height();
            require(bestLit > 50 && stats.black > .12*pixels,label+"visible artwork with exact black exterior");
            require(motion > .08,label+"authored loop changes real projector pixels");
            for (double time : {-3.125,5.375}) {
                seek(time); const auto before = frame(); seek(time+entry->seconds);
                require(difference(before,frame()) < .2,label+"deterministic loop including negative panel time");
            }
            seek(entry->seconds-.0001); const auto seam = frame(); seek(.0001);
            require(difference(seam,frame()) < .65,label+"continuous loop boundary");
            auto subject = scene.surfaces[0]; subject.patternPhase = cover[id];
            install({backing,subject});
            require(PotatoCutoutCheck::retainsUnderlayer(best,frame(),baseColour),label+"transparent exterior preserves the coloured lower layer");
            install({subject}); seek(cover[id]);
            const auto full = frame(); scene.surfaces[0].patternSize = 34;
            require(difference(full,frame()) > .08,label+"size changes output artwork");
            scene.surfaces[0] = subject; scene.surfaces[0].fx.density = 4; const auto sparse = frame();
            scene.surfaces[0].fx.density = 80;
            require(difference(sparse,frame()) > .015,label+"density changes output artwork");
            scene.surfaces[0] = subject; scene.surfaces[0].fx.flow = 0; const auto stillFlow = frame();
            scene.surfaces[0].fx.flow = 100;
            require(difference(stillFlow,frame()) > .015,label+"flow changes output artwork");
            auto mapped = subject; mapped.corners = routePanels(blackPath)[0].corners;
            mapped.subdivide(3); mapped.mesh[5] += QPointF(.025,-.018);
            install({mapped}); const auto projected = window.output->grabFramebuffer();
            const auto editor = window.canvas->grabFramebuffer();
            require(PotatoHarvestCheck::difference(
                PotatoHarvestCheck::samples(projected,window.output->canvasRect(),window.output->size(),mapped),
                PotatoHarvestCheck::samples(editor,window.canvas->canvasRect(),window.canvas->size(),mapped)) < 8,
                label+"editor and projector agree on a deformed panel");
            require(blackOutside(frame(),outline(mapped)),label+"rotated panel clips artwork to its actual mesh");
        }

        const auto panels = routePanels(blackPath);
        for (const auto &surface : panels) require(surface.valid(),"irregular route fixture is valid");
        QPainterPath routeClip; for (const auto &surface : panels) routeClip = routeClip.united(outline(surface));
        auto route = [&](int id) {
            install(panels);
            PotatoDynamic::Settings settings; settings.effect = id; settings.playing = false;
            settings.members = identities(panels); scene.setDynamic(settings);
        };
        for (int id = 3; id <= 7; ++id) {
            const QString label = QString("route %1: ").arg(id);
            auto *action = window.template findChild<QAction*>(QString("devfestRoute%1").arg(id));
            require(action && reachable(menu->actions(),action),label+"native collection action");
            install(panels);
            if (action) {
                const auto beforeChoice = scene.json(); action->trigger();
                auto *chooser = window.template findChild<QDialog*>("devfestRouteChooser");
                require(chooser && scene.json() == beforeChoice,label+"opening chooser leaves saved content alone");
                if (id == 3 && chooser) {
                    chooser->reject(); QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
                    require(scene.json() == beforeChoice,"cancelling route chooser preserves the project");
                    action->trigger(); chooser = window.template findChild<QDialog*>("devfestRouteChooser");
                }
                auto *choices = chooser ? chooser->findChild<QListWidget*>("devfestRouteChoices") : nullptr;
                auto *apply = chooser ? chooser->findChild<QPushButton*>("applyDevfestRoute") : nullptr;
                require(choices && apply,label+"route chooser offers actual member choices and Apply");
                if (choices && apply) {
                    for (int row = 0; row < choices->count(); ++row) choices->item(row)->setCheckState(Qt::Checked);
                    apply->click(); QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
                }
            }
            require(scene.dynamic.effect == id && scene.dynamic.members == identities(panels),label+"Apply joins selected route identities");
            auto settings = scene.dynamic; settings.effect = id; settings.playing = false;
            settings.members = identities(panels); scene.setDynamic(settings);
            const double period = routePeriod(scene);
            require(std::isfinite(period) && period > 1 && period <= 180,label+"bounded geometry-derived loop");
            if (!std::isfinite(period) || period <= 1 || period > 180) continue;
            QImage first, best; int peak = -1; int visits[3]{}; double motion = 0; bool gapsBlack = true;
            for (int i = 0; i < 24; ++i) {
                const double time = period*(i+.37)/24; seek(time); const auto image = frame();
                if (i == 0) first = image;
                motion = std::max(motion,difference(first,image)); gapsBlack &= blackOutside(image,routeClip);
                for (int member = 0; member < 3; ++member) visits[member] += litInside(image,outline(panels[member]));
                const int lit = coverage(image).lit;
                if (lit > peak) { peak = lit; best = image; cover[id] = time; }
            }
            // Uniform samples can miss a brief edge crossing. Inspect every
            // departure and gap midpoint as well, with the same native pixels.
            const auto tour = PotatoDynamic::DevFest::makeRoute(scene.dynamic,scene.dynamicSurfaces);
            for (const auto &visit : tour.visits) if (visit.end > visit.depart+.001) {
                for (double time : {visit.depart-.02,(visit.depart+visit.end)*.5}) {
                    seek(time); gapsBlack &= blackOutside(frame(),routeClip);
                }
            }
            require(peak > 30 && motion > .025,label+"one moving performance renders across the route");
            require(visits[0] > 20 && visits[1] > 20 && visits[2] > 20,label+"same route visits low, raised and distant panels");
            require(gapsBlack,label+"wide gaps and concave mesh exterior stay exactly black throughout the loop");
            seek(period*.231); const auto before = frame(); seek(period*1.231);
            require(difference(before,frame()) < .2,label+"same geometry and time repeat exactly after a loop");
            seek(period-.0001); const auto seam = frame(); seek(.0001);
            require(difference(seam,frame()) < .65,label+"continuous loop boundary");
            seek(cover[id]); const auto rawOutput = window.output->grabFramebuffer();
            const auto rawEditor = window.canvas->grabFramebuffer(); double viewDifference = 0;
            for (const auto &surface : scene.surfaces) viewDifference = std::max(viewDifference,PotatoHarvestCheck::difference(
                PotatoHarvestCheck::samples(rawOutput,window.output->canvasRect(),window.output->size(),surface),
                PotatoHarvestCheck::samples(rawEditor,window.canvas->canvasRect(),window.canvas->size(),surface)));
            require(viewDifference < 8,label+"editor and projector share the same route time and geometry");
            for (auto &surface : scene.surfaces) surface.media = bluePath;
            scene.touch(true); seek(cover[id]);
            require(underlayHeld(best,frame(),routeClip,baseColour),label+"overlay preserves each panel's coloured base content");
            scene.dynamic.brightness = 0; scene.rebuildDynamic();
            // Check the exact blue baseline without requiring any foreground at zero brightness.
            scene.dynamic.effect = 0; scene.rebuildDynamic(); const auto justBase = frame();
            scene.dynamic.effect = id; scene.rebuildDynamic(); seek(cover[id]);
            require(difference(justBase,frame()) < .15,label+"zero overlay brightness leaves base content intact");
        }

        route(3); scene.select(0); window.showDynamicControls();
        const QStringList original = scene.dynamic.members;
        members->setCurrentRow(1); up->click();
        QStringList moved = original; moved.swapItemsAt(0,1);
        require(scene.dynamic.members == moved && activeIdentities(scene) == moved,"Move up updates saved and rendered route order");
        for (int i = 0; i < members->count(); ++i) if (members->item(i)->data(Qt::UserRole).toString() == original[1]) members->setCurrentRow(i);
        down->click(); require(scene.dynamic.members == original,"Move down restores route order");
        auto reordered = scene.dynamic; reordered.members = {original[0],original[2],original[1]}; scene.setDynamic(reordered);
        nearest->click(); require(scene.dynamic.members == original,"Auto nearest follows this fixture's nearest panel centres");
        const double directionTime = routePeriod(scene)*.27;
        seek(directionTime); const auto forwardPixels = frame();
        reverse->setChecked(true); seek(directionTime);
        require(difference(forwardPixels,frame()) > .015,"route direction changes actual projected travel");
        size->setValue(140); brightness->setValue(72);
        const auto beforeGap = scene.json(); gap->setValue(160); const auto afterGap = scene.json();
        require(scene.dynamic.routeReverse && scene.dynamic.actorSize == 140 && scene.dynamic.brightness == 72
                && scene.dynamic.gapSpeed == 160,"route controls update saved settings");
        scene.undo(); require(scene.json() == beforeGap,"gap speed edit has Undo");
        scene.redo(); require(scene.json() == afterGap,"gap speed edit has Redo");
        QString error; const auto saved = scene.json();
        require(scene.save(temp.filePath("route.pmap"),error) && scene.load(temp.filePath("route.pmap"),error)
                && scene.json() == saved,"route identities, order, direction and controls survive reopen: "+error);

        // An empty active route is intentional. Editing a different control
        // must not silently add the selected panel back into the performance.
        route(3); scene.select(0);
        for (int pass = 0; pass < panels.size(); ++pass) {
            QListWidgetItem *checked = nullptr;
            for (int row = 0; row < members->count(); ++row)
                if (members->item(row)->checkState() == Qt::Checked) { checked = members->item(row); break; }
            if (!checked) break;
            checked->setCheckState(Qt::Unchecked); // Refresh rebuilds/reorders this list.
        }
        require(scene.dynamic.members.isEmpty() && scene.dynamicSurfaces.isEmpty(),"unchecking every route member leaves an empty active route");
        auto *speed = window.template findChild<QSpinBox*>("dynamicSpeed");
        require(speed,"native route speed control exists");
        if (speed) speed->setValue(137);
        require(scene.dynamic.effect == 3 && scene.dynamic.speed == 137 && scene.dynamic.members.isEmpty()
                && scene.dynamicSurfaces.isEmpty(),"speed edit preserves explicitly empty route membership");
        pause->setChecked(false); const bool emptyWhilePlaying = scene.dynamic.members.isEmpty() && scene.dynamicSurfaces.isEmpty();
        pause->setChecked(true);
        require(emptyWhilePlaying && scene.dynamic.members.isEmpty() && scene.dynamicSurfaces.isEmpty(),"Play and Pause preserve explicitly empty route membership");

        // A real drop in empty mapped space opens the chooser without creating
        // a provisional panel that would survive cancellation.
        install(panels); scene.select(0); scene.dirty = false;
        const auto beforeDrop = scene.json(); const auto beforeDropCount = scene.surfaces.size();
        const auto canvasRect = window.canvas->canvasRect();
        const QPointF emptyPoint(canvasRect.left()+canvasRect.width()*.02,canvasRect.top()+canvasRect.height()*.02);
        QMimeData routeMime; routeMime.setData("application/x-potato-pattern","1003");
        QDragEnterEvent routeEnter(emptyPoint.toPoint(),Qt::CopyAction,&routeMime,Qt::LeftButton,Qt::NoModifier);
        QApplication::sendEvent(window.canvas,&routeEnter);
        QDropEvent routeDrop(emptyPoint,Qt::CopyAction,&routeMime,Qt::LeftButton,Qt::NoModifier);
        QApplication::sendEvent(window.canvas,&routeDrop);
        auto *dropChooser = window.template findChild<QDialog*>("devfestRouteChooser");
        require(routeEnter.isAccepted() && routeDrop.isAccepted() && dropChooser,"route drag/drop onto empty canvas reaches the native chooser");
        if (dropChooser) { dropChooser->reject(); QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete); }
        require(scene.surfaces.size() == beforeDropCount && scene.json() == beforeDrop && !scene.dirty,
                "cancelling an empty-canvas route drop preserves surface count, saved data and clean state");

        auto *library = window.template findChild<QListWidget*>("animationLibrary");
        auto *category = window.template findChild<QComboBox*>("animationCategory");
        auto *search = window.template findChild<QLineEdit*>("animationSearch");
        auto *applyAnimation = window.template findChild<QPushButton*>("applyAnimation");
        require(library && category && search && applyAnimation,"native animation browser controls exist");
        if (library && category && search && applyAnimation) {
            search->clear(); category->setCurrentIndex(category->findData("devfest2026"));
            int routeRow = -1;
            for (int row = 0; row < library->count(); ++row)
                if (library->item(row)->data(Qt::UserRole).toInt() == 1003) { routeRow = row; break; }
            require(routeRow >= 0,"browser exposes the routed Courier item");
            if (routeRow >= 0) library->setCurrentRow(routeRow);
            require(applyAnimation->text().startsWith("Choose route panels"),"selecting a route labels Apply as panel selection");
            category->setCurrentIndex(category->findData("patterns"));
            require(library->currentItem() && library->currentItem()->data(Qt::UserRole).toInt() < 1000
                    && applyAnimation->text() == "Apply to surface","filtering to Patterns restores the surface Apply label");
        }

        route(3); scene.surfaces[1].id = scene.surfaces[0].id; scene.touch(true);
        auto onlyFirst = scene.dynamic; onlyFirst.members = {scene.surfaces[0].routeUid}; scene.setDynamic(onlyFirst);
        require(scene.dynamicSurfaces.size() == 1 && scene.dynamicSurfaces[0].instanceIndex == 0,
                "duplicate legacy IDs do not enrol an unrelated route member");
        seek(routePeriod(scene)*.3);
        require(litInside(frame(),outline(scene.surfaces[1])) == 0,"unselected duplicate-ID panel receives no route pixels");
        auto *duplicate = window.template findChild<QPushButton*>("duplicateSurfaceButton");
        auto *remove = window.template findChild<QPushButton*>("deleteSurfaceButton");
        require(duplicate && remove,"native Duplicate and Delete controls remain available");
        if (duplicate && remove) {
            scene.select(0); const QString uid = scene.surfaces[0].routeUid; duplicate->click();
            require(scene.surfaces.size() == 4 && scene.current() && scene.current()->routeUid != uid
                    && scene.dynamicSurfaces.size() == 1,"duplicating a panel preserves unique identity and route membership");
            scene.select(0); remove->click();
            require(scene.dynamicSurfaces.isEmpty(),"deleting the member cannot transfer its route to its duplicate");
            scene.undo(); require(scene.dynamicSurfaces.size() == 1 && scene.dynamicSurfaces[0].id == uid,
                                  "Undo restores the original route member identity");
        }
        route(3); scene.surfaces[1].visible = false; scene.touch(true);
        require(scene.dynamicSurfaces.size() == 2 && !activeIdentities(scene).contains(panels[1].routeUid),"hidden route member is excluded");

        // Base animation must remain alive while the routed overlay is paused.
        route(3); pause->setChecked(false); seek(routePeriod(scene)*.2);
        const auto playingTime = scene.dynamicElapsed; scene.dirty = false; const auto playingProject = scene.json(); tick();
        require(scene.dynamicElapsed > playingTime && !scene.dirty && scene.json() == playingProject,
                "native Play control advances the shared clock without changing saved work");
        pause->setChecked(true); scene.setPattern(0,1); scene.surfaces[0].patternPlaying = true;
        scene.surfaces[0].patternSpeed = 300; seek(routePeriod(scene)*.2);
        const auto pausedTime = scene.dynamicElapsed; const auto pausedPixels = frame();
        const auto clean = scene.json(); scene.dirty = false; tick();
        require(scene.dynamicElapsed == pausedTime && scene.surfaces[0].patternPhase > pausedTime,
                "paused route keeps its clock while base content continues");
        require(difference(pausedPixels,frame()) > .015,"continuing base motion reaches the real projector under a paused overlay");
        require(!scene.dirty && scene.json() == clean,"animation ticks do not alter saved settings or dirty state");
        scene.surfaces[0].patternPlaying = false; const auto frozen = frame(); tick();
        require(frame() == frozen,"paused overlay and paused base hold exact pixels");

        install({panel(28)}); scene.select(0);
        const auto beforeTitle = scene.json(); title->setText("SHANE DEVFEST");
        QMetaObject::invokeMethod(title,"editingFinished",Qt::DirectConnection);
        require(QJsonDocument(scene.json()).toJson().contains("SHANE DEVFEST"),"custom title changes saved scene data");
        const auto titled = scene.json(); scene.undo(); require(scene.json() == beforeTitle,"title edit has Undo");
        scene.redo(); require(scene.json() == titled,"title edit has Redo");
        require(scene.save(temp.filePath("title.pmap"),error) && scene.load(temp.filePath("title.pmap"),error)
                && scene.json() == titled,"custom title survives save and reopen: "+error);
        require(potatoProjectSupport("0.9.11").schema == 3,"0.9.11 retains schema 3 actor-control compatibility");

        // The optional external path is accepted only with this disposable marker.
        // The upgrade script uses this to test the genuine app-created v4 recovery
        // file with the retained 0.9.14 runtime, rather than fabricating a backup.
        QString oldPath = upgrade.isEmpty() ? temp.filePath("upgrade.pmap") : upgrade;
        bool migrationReady = true;
        if (upgrade.isEmpty()) {
            install({panel(27)});
            require(scene.json()["version"].toInt() == 4,"legacy cutout stays schema 4 before event features");
            migrationReady = scene.save(oldPath,error);
        } else {
            migrationReady = bytes(QDir(QFileInfo(oldPath).absolutePath()).filePath(".devfest-native-fixture")) == "PotatoDevfestFixture/1\n";
            require(migrationReady,"external upgrade fixture has the disposable-test marker");
        }
        const QByteArray originalBytes = migrationReady ? bytes(oldPath) : QByteArray();
        migrationReady = migrationReady && !originalBytes.isEmpty()
            && QJsonDocument::fromJson(originalBytes).object()["version"].toInt() == 4 && scene.load(oldPath,error);
        require(migrationReady,"load authentic schema 4 upgrade fixture: "+error);
        if (migrationReady && !scene.surfaces.isEmpty()) {
            scene.setPattern(int(scene.surfaces.size())-1,29); scene.surfaces.last().patternPlaying = false;
            require(scene.json()["version"].toInt() == 5 && scene.save(oldPath,error),"event feature saves schema 5: "+error);
            const auto eventProject = scene.json();
            const QString recovery = oldPath+".v4-recovery.pmap";
            require(bytes(recovery) == originalBytes,"permanent schema 4 recovery retains exact original bytes");
            require(QFileInfo(potatoRecoveryProject(oldPath,"0.9.14")).absoluteFilePath() == QFileInfo(recovery).absoluteFilePath(),
                    "rollback guidance chooses the real schema 4 recovery for 0.9.14");
            require(potatoRecoveryProject(oldPath,"0.9.15") == oldPath,"current runtime keeps the event project as its compatible reopen target");
            require(scene.load(recovery,error) && scene.json()["version"].toInt() == 4,"schema 4 recovery remains readable: "+error);
            require(scene.load(oldPath,error) && scene.json() == eventProject,"schema 5 upgrade reopens without losing geometry: "+error);

            // Simulate a later edit in the retained v4 app, then a second v5
            // upgrade. The old canonical recovery must survive and the new
            // collision-safe recovery must become the rollback reopen target.
            bool laterReady = scene.load(recovery,error);
            if (laterReady) {
                scene.renameSurface(int(scene.surfaces.size())-1,"Later legacy edit");
                laterReady = scene.json()["version"].toInt() == 4 && scene.save(oldPath,error);
            }
            require(laterReady,"save a later schema 4 edit before a second event upgrade: "+error);
            if (laterReady) {
                const QByteArray laterBytes = bytes(oldPath);
                const QString hashRecovery = oldPath+".v4-"+QString::fromLatin1(QCryptographicHash::hash(laterBytes,QCryptographicHash::Sha256).toHex())+".pmap";
                // Make ordering explicit even on filesystems that round times.
                QFile canonical(recovery);
                require(canonical.open(QIODevice::ReadWrite) && canonical.setFileTime(QDateTime::currentDateTimeUtc().addSecs(-5),QFileDevice::FileModificationTime),
                        "original canonical recovery predates the second upgrade");
                canonical.close();
                scene.setPattern(int(scene.surfaces.size())-1,29); scene.surfaces.last().patternPlaying = false;
                require(scene.save(oldPath,error) && scene.json()["version"].toInt() == 5,"second event upgrade saves schema 5: "+error);
                require(laterBytes != originalBytes && bytes(recovery) == originalBytes && bytes(hashRecovery) == laterBytes,
                        "second upgrade preserves both canonical and hash-named legacy bytes");
                const QString latest = potatoRecoveryProject(oldPath,"0.9.14");
                require(QFileInfo(latest).absoluteFilePath() == QFileInfo(hashRecovery).absoluteFilePath(),
                        "0.9.14 rollback chooses the latest compatible hash-named recovery");
                require(scene.load(latest,error) && scene.json()["version"].toInt() == 4
                        && scene.surfaces.last().name == "Later legacy edit","latest legacy recovery reopens the later edit: "+error);

                auto damaged = QJsonDocument::fromJson(laterBytes).object();
                auto damagedSurfaces = damaged["surfaces"].toArray();
                auto damagedSurface = damagedSurfaces[0].toObject(); damagedSurface.remove("mesh");
                damagedSurfaces[0] = damagedSurface; damaged["surfaces"] = damagedSurfaces;
                const QByteArray damagedBytes = QJsonDocument(damaged).toJson();
                const QString damagedPath = oldPath+".v4-"+QString::fromLatin1(QCryptographicHash::hash(damagedBytes,QCryptographicHash::Sha256).toHex())+".pmap";
                QFile damagedFile(damagedPath);
                require(damagedFile.open(QIODevice::WriteOnly) && damagedFile.write(damagedBytes) == damagedBytes.size(),
                        "write parseable recovery with a missing mesh");
                damagedFile.close();
                require(damagedFile.open(QIODevice::ReadWrite) && damagedFile.setFileTime(QDateTime::currentDateTimeUtc().addSecs(5),QFileDevice::FileModificationTime),
                        "damaged recovery has the newest timestamp");
                damagedFile.close();
                require(QFileInfo(damagedPath).lastModified() > QFileInfo(hashRecovery).lastModified()
                        && QFileInfo(potatoRecoveryProject(oldPath,"0.9.14")).absoluteFilePath() == QFileInfo(hashRecovery).absoluteFilePath(),
                        "rollback skips a newer damaged recovery and selects the valid later legacy edit");
                auto invalidStamp = QFileInfo(damagedPath).lastModified();
                auto skipsNewestRecovery = [&](const QJsonObject &candidate) {
                    const auto candidateBytes = QJsonDocument(candidate).toJson();
                    const auto candidatePath = oldPath+".v4-"+QString::fromLatin1(QCryptographicHash::hash(candidateBytes,QCryptographicHash::Sha256).toHex())+".pmap";
                    QFile file(candidatePath);
                    if (!file.open(QIODevice::WriteOnly) || file.write(candidateBytes) != candidateBytes.size()) return false;
                    file.close(); invalidStamp = invalidStamp.addSecs(5);
                    if (!file.open(QIODevice::ReadWrite) || !file.setFileTime(invalidStamp,QFileDevice::FileModificationTime)) return false;
                    file.close();
                    return QFileInfo(candidatePath).lastModified() > QFileInfo(damagedPath).lastModified()
                        && QFileInfo(potatoRecoveryProject(oldPath,"0.9.14")).absoluteFilePath() == QFileInfo(hashRecovery).absoluteFilePath();
                };
                auto duplicateRoutes = QJsonDocument::fromJson(laterBytes).object();
                auto duplicateSurfaces = duplicateRoutes["surfaces"].toArray();
                auto repeatedSurface = duplicateSurfaces[0].toObject();
                repeatedSurface["id"] = "duplicate-route-recovery-probe";
                duplicateSurfaces.append(repeatedSurface); duplicateRoutes["surfaces"] = duplicateSurfaces;
                require(skipsNewestRecovery(duplicateRoutes),"rollback rejects a newest recovery with duplicate routeUid values");
                auto missingEndpoint = QJsonDocument::fromJson(laterBytes).object();
                const auto endpoint = missingEndpoint["surfaces"].toArray()[0].toObject()["routeUid"].toString();
                missingEndpoint["connections"] = QJsonArray{QJsonObject{{"a",endpoint},{"b","absent-route-recovery-probe"},
                    {"edgeA",0},{"edgeB",2},{"beginB",0},{"endB",1},{"tied",false}}};
                require(skipsNewestRecovery(missingEndpoint),"rollback rejects a newest recovery with a missing connection endpoint");
                require(scene.load(oldPath,error) && scene.json()["version"].toInt() == 5,"latest event project remains reopenable after recovery checks: "+error);
            }
        }

        if (!failures.isEmpty()) { finish(); return; }
        if (!still.isEmpty() || !frames.isEmpty()) {
            if (isDevfestRoute(film)) route(film); else install({panel(film)});
            const double period = isDevfestRoute(film) ? routePeriod(scene) : devfestEntry(film,false)->seconds;
            seek(cover.value(film,period*.3));
            if (!still.isEmpty()) {
                require(QDir().mkpath(QFileInfo(still).absolutePath()) && projection(*window.output,{640,360}).save(still),"save native still");
            }
            if (!frames.isEmpty()) {
                const int count = int(std::ceil(period*fps));
                require(count > 1 && count <= 4320 && QDir().mkpath(frames),"bounded single-loop frame directory");
                if (failures.isEmpty()) {
                    for (int index = 0; index < count; ++index) {
                        seek(double(index)/fps);
                        const QString path = QDir(frames).filePath(QString("frame-%1.png").arg(index,5,10,QChar('0')));
                        if (!projection(*window.output,{640,360}).save(path)) { require(false,"save motion frame "+path); break; }
                    }
                    QFile manifest(QDir(frames).filePath("capture.json"));
                    const QByteArray metadata = QJsonDocument(QJsonObject{{"effect",film},{"routed",isDevfestRoute(film)},
                        {"periodSeconds",period},{"fps",fps},{"frames",count},{"width",640},{"height",360}}).toJson();
                    require(manifest.open(QIODevice::WriteOnly) && manifest.write(metadata) == metadata.size(),"save capture timing metadata");
                }
            }
        }
        finish();
    });
}
