#ifndef MBTILESTILESOURCE_H
#define MBTILESTILESOURCE_H

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QImage>
#include <QDebug>
#include <QFileInfo>
#include <QStringList>
#include <QUuid>
#include <qmath.h>
#include "MapTileSource.h"

/**
 * @brief 读取本地 MBTiles 文件（SQLite）的瓦片源。
 *
 * 兼容两种常见布局：
 *   1. 单表：tiles(zoom_level, tile_column, tile_row, tile_data)
 *   2. 规范布局：map + images 两张表，tiles 是指向它们的 VIEW
 *      （hangzhou.mbtiles 就是这种，列名同样是 tile_column）
 * 另外兼容少数下载器把列写成 tile_col 的文件。
 *
 * 用法：
 *   MBTilesTileSource * src = new MBTilesTileSource("D:/code/mbtiles/hangzhou.mbtiles");
 *   if (!src->isValid()) { ... }   // 构造函数内部已经调用过 init()
 */
class MAPGRAPHICSSHARED_EXPORT MBTilesTileSource : public MapTileSource
{
    Q_OBJECT
public:
    // 注意：基类 MapTileSource 构造函数没有参数，所以这里也不传 parent
    explicit MBTilesTileSource(const QString &filePath);
    ~MBTilesTileSource();

    /**
     * @brief 打开数据库并读取元数据。构造函数会自动调用一次；
     * 打开失败时可以修好文件后手动再调一次重试。
     * @return true 表示数据库已打开且结构可用
     */
    bool init();

    /// init() 是否成功
    bool isValid() const;

    QString filePath() const;

    // 必须重写的坐标系转换函数（Web墨卡托投影标准）
    QPointF ll2qgs(const QPointF& ll, quint8 zoomLevel) const override;
    QPointF qgs2ll(const QPointF& qgs, quint8 zoomLevel) const override;

    // 必须重写的地图信息函数
    quint64 tilesOnZoomLevel(quint8 zoomLevel) const override;
    quint16 tileSize() const override;
    quint8 minZoomLevel(QPointF ll = QPointF()) override;
    quint8 maxZoomLevel(QPointF ll = QPointF()) override;
    QString name() const override;
    QString tileFileExtension() const override;

protected:
    // 核心：重写异步获取瓦片的函数
    void fetchTile(quint32 x, quint32 y, quint8 z) override;

private:
    /// 探测 tiles 里坐标列到底叫 tile_column 还是 tile_col
    void detectCoordinateColumn();
    /// 从 metadata 表读 minzoom/maxzoom（没有 metadata 表就退化成扫 tiles 表）
    void readZoomRange();
    /// 取不到瓦片时给客户端一张占位图（不写缓存）
    void deliverPlaceholder(quint32 x, quint32 y, quint8 z);

    QSqlDatabase m_db;
    QString m_filePath;
    QString m_connectionName;

    /// tiles 表里存放"列号"的那一列叫什么名字
    QString m_tileColumnName;

    quint8 m_minZoom;
    quint8 m_maxZoom;

    bool m_valid;
};

#endif // MBTILESTILESOURCE_H
