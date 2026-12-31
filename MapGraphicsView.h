#ifndef MAPGRAPHICSVIEW_H
#define MAPGRAPHICSVIEW_H

#include <QWidget>
#include <QPointer>
#include <QSharedPointer>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QList>
#include <QContextMenuEvent>
#include <QVector3D>
#include <QStringBuilder>
#include <QHash>

#include "MapGraphicsScene.h"
#include "MapGraphicsObject.h"
#include "MapTileSource.h"
#include "MapGraphics_global.h"

#include "guts/MapTileGraphicsObject.h"
#include "guts/PrivateQGraphicsInfoSource.h"

class MAPGRAPHICSSHARED_EXPORT MapGraphicsView : public QWidget, public PrivateQGraphicsInfoSource
{
    Q_OBJECT
public:
    enum DragMode
    {
        NoDrag,
        ScrollHandDrag,
        RubberBandDrag
    };

    enum ZoomMode
    {
        CenterZoom,
        MouseZoom
    };

public:
    explicit MapGraphicsView(MapGraphicsScene * scene=0, QWidget * parent = 0);
    virtual ~MapGraphicsView();

    QPointF center() const;
    void centerOn(const QPointF& pos);
    void centerOn(qreal longitude, qreal latitude);
    void centerOn(const MapGraphicsObject * item);

    QPointF mapToScene(const QPoint viewPos) const;

    MapGraphicsView::DragMode dragMode() const;
    void setDragMode(MapGraphicsView::DragMode);

    MapGraphicsScene * scene() const;
    void setScene(MapGraphicsScene *);

    //pure-virtual from PrivateQGraphicsInfoSource
    QSharedPointer<MapTileSource> tileSource() const;

    /**
     * @brief Sets the tile source that this view will pull from.
     * MapGraphicsView does NOT take ownership of the tile source.
     *
     * @param tSource
     */
    void setTileSource(QSharedPointer<MapTileSource> tSource);

    //pure-virtual from PrivateQGraphicsInfoSource
    quint8 zoomLevel() const;
    void setZoomLevel(quint8 nZoom, ZoomMode zMode = CenterZoom);

    void zoomIn(ZoomMode zMode = CenterZoom);
    void zoomOut(ZoomMode zMode = CenterZoom);

    void rotate(qreal rotation);
    
signals:
    void zoomLevelChanged(quint8 nZoom);
    // 鼠标在地图上移动或缩放时发出当前指针对应的经纬度（x=经度，y=纬度）
    void mouseGeoPosChanged(const QPointF &lonLat);
    // 鼠标双击地图时发出当前经纬度与按键类型（测距/标点落点使用）
    void mouseGeoDoubleClicked(const QPointF &lonLat, Qt::MouseButton button);
    // 鼠标按下地图时发出当前经纬度与按键类型
    void mouseGeoPressed(const QPointF &lonLat, Qt::MouseButton button);
    // 右键点击地图空白区域（未被任何图元菜单消费）时发出当前经纬度
    void blankContextMenuRequested(const QPointF &lonLat);
    // 地图视图接收到键盘按键时发出键值（如 Qt::Key_Escape）
    void keyPressed(int key);
    
public slots:

protected slots:
    virtual void handleChildMouseDoubleClick(QMouseEvent * event);
    virtual void handleChildMouseMove(QMouseEvent * event);
    virtual void handleChildMousePress(QMouseEvent * event);
    virtual void handleChildMouseRelease(QMouseEvent * event);
    virtual void handleChildViewContextMenu(QContextMenuEvent * event);
    virtual void handleChildBlankContextMenu(QContextMenuEvent * event);
    virtual void handleChildViewScrollWheel(QWheelEvent * event);
    virtual void handleChildKeyPress(QKeyEvent * event);

private slots:
    void renderTiles();

protected:
    void doTileLayout();
    void resetQGSSceneSize();

private:
    QPointer<MapGraphicsScene> _scene;
    QPointer<QGraphicsView> _childView;
    QPointer<QGraphicsScene> _childScene;
    QSharedPointer<MapTileSource> _tileSource;

    QSet<MapTileGraphicsObject *> _tileObjects;

    quint8 _zoomLevel;

    DragMode _dragMode;
};

inline uint qHash(const QPointF& key)
{
    const QString temp = QString::number(key.x()) % "," % QString::number(key.y());
    return qHash(temp);
}

#endif // MAPGRAPHICSVIEW_H
