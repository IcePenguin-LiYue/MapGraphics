#ifndef PRIVATEQGRAPHICSVIEW_H
#define PRIVATEQGRAPHICSVIEW_H

#include <QGraphicsView>

class PrivateQGraphicsView : public QGraphicsView
{
    Q_OBJECT
public:
    explicit PrivateQGraphicsView(QWidget *parent = 0);
    PrivateQGraphicsView(QGraphicsScene* scene, QWidget * parent=0);
    virtual ~PrivateQGraphicsView();

protected:
    //virtual from QGraphicsView
    virtual void mouseDoubleClickEvent(QMouseEvent *event);

    //virtual from QGraphicsView
    virtual void mouseMoveEvent(QMouseEvent *event);

    //virtual from QGraphicsView
    virtual void mousePressEvent(QMouseEvent *event);

    //virtual from QGraphicsView
    virtual void mouseReleaseEvent(QMouseEvent *event);

    //virtual from QGraphicsView
    virtual void contextMenuEvent(QContextMenuEvent *event);

    //virtual from QGraphicsView
    virtual void wheelEvent(QWheelEvent *event);

    // 转发键盘按下事件，供外部工具接收 ESC 等快捷键
    virtual void keyPressEvent(QKeyEvent *event);
    
signals:
    void hadMouseDoubleClickEvent(QMouseEvent* event);
    void hadMouseMoveEvent(QMouseEvent * event);
    void hadMousePressEvent(QMouseEvent * event);
    void hadMouseReleaseEvent(QMouseEvent * event);
    void hadContextMenuEvent(QContextMenuEvent *);
    // 当右键菜单未被任何图元消费时发出，表示用户右键点击了空白地图区域
    void hadBlankContextMenuEvent(QContextMenuEvent *event);
    void hadWheelEvent(QWheelEvent *);
    // 键盘按下事件转发信号
    void hadKeyPressEvent(QKeyEvent *event);
    
public slots:
    
};

#endif // PRIVATEQGRAPHICSVIEW_H
