#pragma once
#include "model.h"
#include <QOpenGLWidget>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLShaderProgram>
#include <QOpenGLBuffer>
#include <QOpenGLVertexArrayObject>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QKeyEvent>
#include <array>
#include <memory>

class QOpenGLPaintDevice;

class Canvas : public QOpenGLWidget, protected QOpenGLFunctions_3_3_Core {
    Q_OBJECT
public:
    explicit Canvas(Scene *scene,bool editor,QWidget *parent=nullptr);
    ~Canvas() override;
    bool meshMode=false;
    bool graphicsReady=false;
    quint64 paintedFrames=0;
    // Collected only by the diagnostic profiler; normal drawing creates no queries.
    bool profileRendering=false;
    struct RenderStats {quint64 meshNs=0,meshBuilds=0,uploads=0,gpuNs=0,gpuSamples=0,paintNs=0,composeNs=0,compositions=0,setupNs=0,nativeNs=0;} renderStats;
    QVector<double> profileFrameIntervals;
    QString graphicsError;
    QString graphicsDescription;
    QRectF canvasRect() const;
    void resetView();
    double viewZoom() const {return zoom;}
    void setViewZoom(double value);
signals:
    void viewChanged(double zoom);
    void graphicsInitialized(const QString &description);
    void surfaceContextMenuRequested(int index, const QPoint &globalPosition);
    void animationRequested(int catalogKey);
protected:
    void contextMenuEvent(QContextMenuEvent *) override;
    void initializeGL() override;
    void paintGL() override;
    void mousePressEvent(QMouseEvent *) override;
    void mouseMoveEvent(QMouseEvent *) override;
    void mouseReleaseEvent(QMouseEvent *) override;
    void wheelEvent(QWheelEvent *) override;
    void keyPressEvent(QKeyEvent *) override;
    void dragEnterEvent(QDragEnterEvent *) override;
    void dropEvent(QDropEvent *) override;
private:
    Scene *scene;
    bool editor;
    QElapsedTimer profilePaintClock,profileComposeClock;
    std::unique_ptr<QOpenGLPaintDevice> overlayPaintDevice;
    QOpenGLShaderProgram program;
    QOpenGLBuffer buffer{QOpenGLBuffer::VertexBuffer};
    QOpenGLVertexArrayObject vao;
    quint64 surfaceUploadedRevision=0;
    void uploadSurfaceGeometry();
    QOpenGLShaderProgram dynamicProgram;
    QOpenGLShaderProgram entranceProgram;
    QOpenGLBuffer entranceBuffer{QOpenGLBuffer::VertexBuffer};
    QOpenGLVertexArrayObject entranceVao;
    quint64 entranceUploadedRevision=0;
    void drawEntrance();
    QOpenGLBuffer dynamicBuffer{QOpenGLBuffer::VertexBuffer};
    QOpenGLVertexArrayObject dynamicVao;
    GLuint profileQueries[4]{};
    bool profilePending[4]{};
    int activeProfileQuery=-1;
    quint64 dynamicUploadedRevision=0;
    QPainterPath gridEmptyClip;
    QRectF gridViewRect;
    QSize gridOutputSize;
    quint64 gridRevision=0;
    void drawDynamic(const Surface &surface,int surfaceIndex);
    struct Texture {GLuint id=0,chroma=0;quint64 revision=0;QSize size;bool yuv=false;};
    QHash<QString,Texture> textures;
    struct TypeTexture {GLuint id=0;std::array<float,12> ratios{};quint64 used=0;};
    QHash<QString,TypeTexture> devfestTypes;
    quint64 typeUse=0;
    void bindDevfestType(const QString &title);
    double zoom=1;
    QPointF pan,lastMouse,dragStart;
    int activeHandle=-1;
    bool dragging=false,panning=false;
    Surface dragOriginal;
    QPointF normalized(const QPointF &) const;
    QPointF screenPoint(const QPointF &) const;
    int hitSurface(const QPointF &) const;
    QVector<QPointF> handles(const Surface &) const;
    void cleanup();
};
