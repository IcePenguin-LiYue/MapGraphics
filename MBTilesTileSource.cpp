#include "MBTilesTileSource.h"

MBTilesTileSource::MBTilesTileSource(const QString &filePath)
    : MapTileSource(),          // 基类无参构造
      m_filePath(filePath),
      m_tileColumnName("tile_column"),
      m_minZoom(1),
      m_maxZoom(18),
      m_valid(false)
{
    // 离线模式下不需要缓存
    this->setCacheMode(MapTileSource::NoCaching);

    //构造函数只负责保存参数，真正的打开/探测都放在 init() 里
    init();
}

MBTilesTileSource::~MBTilesTileSource()
{
    if (m_db.isOpen())
    {
        m_db.close();
    }

    m_db = QSqlDatabase();

    if (!m_connectionName.isEmpty())
    {
        QSqlDatabase::removeDatabase(m_connectionName);
    }
}

bool MBTilesTileSource::init()
{
    if (m_db.isOpen())
        return true;

    m_valid = false;
    m_minZoom = 1;
    m_maxZoom = 18;
    m_tileColumnName = "tile_column";

    if (m_filePath.isEmpty() || !QFileInfo(m_filePath).exists())
    {
        qDebug() << "MBTiles 文件不存在:" << m_filePath;
        return false;
    }

    //连接名必须全局唯一，否则同一个文件被创建两次时会互相覆盖连接
    m_connectionName = QString("MBTiles_%1")
            .arg(QUuid::createUuid().toString().remove('{').remove('}').remove('-'));

    m_db = QSqlDatabase::addDatabase("QSQLITE", m_connectionName);
    m_db.setDatabaseName(m_filePath);
    m_db.setConnectOptions("QSQLITE_OPEN_READONLY");

    if (!m_db.open())
    {
        qDebug() << "无法打开 MBTiles 文件:" << m_filePath << m_db.lastError().text();
        return false;
    }

    //探测 tiles 里坐标列的名字，并读取 zoom 范围
    this->detectCoordinateColumn();
    this->readZoomRange();

    m_valid = true;

    qDebug() << "MBTiles 已加载:" << m_filePath
             << "zoom" << m_minZoom << "-" << m_maxZoom
             << "坐标列" << m_tileColumnName;

    return true;
}

bool MBTilesTileSource::isValid() const
{
    return m_valid;
}

QString MBTilesTileSource::filePath() const
{
    return m_filePath;
}

void MBTilesTileSource::detectCoordinateColumn()
{
    QStringList columns;

    QSqlQuery query(m_db);
    if (query.exec("PRAGMA table_info(tiles)"))
    {
        while (query.next())
        {
            //PRAGMA table_info 的第 2 列（索引 1）是列名
            columns << query.value(1).toString();
        }
    }

    if (columns.contains("tile_column"))
    {
        m_tileColumnName = "tile_column";   //标准 MBTiles（含 map+images 视图布局）
    }
    else if (columns.contains("tile_col"))
    {
        m_tileColumnName = "tile_col";      //部分下载器导出的非标准写法
    }
    else
    {
        qDebug() << "tiles 里找不到坐标列，现有列:" << columns;
    }
}

void MBTilesTileSource::readZoomRange()
{
    bool haveMinZoom = false;
    bool haveMaxZoom = false;

    QSqlQuery query(m_db);
    if (query.exec("SELECT name, value FROM metadata"))
    {
        while (query.next())
        {
            const QString name = query.value(0).toString().trimmed().toLower();
            const QString value = query.value(1).toString().trimmed();
            bool ok = false;

            if (name == "minzoom")
            {
                const int z = value.toInt(&ok);
                if (ok && z >= 0 && z <= 30)
                {
                    m_minZoom = (quint8)z;
                    haveMinZoom = true;
                }
            }
            else if (name == "maxzoom")
            {
                const int z = value.toInt(&ok);
                if (ok && z >= 0 && z <= 30)
                {
                    m_maxZoom = (quint8)z;
                    haveMaxZoom = true;
                }
            }
        }
    }

    //没有 metadata 表（非标准 MBTiles）或字段缺失时，直接问 tiles 表
    if (!haveMinZoom || !haveMaxZoom)
    {
        QSqlQuery rangeQuery(m_db);
        if (rangeQuery.exec("SELECT MIN(zoom_level), MAX(zoom_level) FROM tiles")
                && rangeQuery.next())
        {
            if (!haveMinZoom && !rangeQuery.value(0).isNull())
                m_minZoom = (quint8)rangeQuery.value(0).toInt();

            if (!haveMaxZoom && !rangeQuery.value(1).isNull())
                m_maxZoom = (quint8)rangeQuery.value(1).toInt();
        }
    }

    if (m_maxZoom < m_minZoom)
        m_maxZoom = m_minZoom;
}

// --- 以下是基于 Web 墨卡托投影的标准实现，直接抄 ---

QPointF MBTilesTileSource::ll2qgs(const QPointF &ll, quint8 zoomLevel) const
{
    const double tileWidth = this->tileSize();
    const double worldSize = tileWidth * qPow(2, zoomLevel);
    const double lon = ll.x();
    const double lat = ll.y();

    // 经度映射到 X
    const double x = (lon + 180.0) / 360.0 * worldSize;
    // 纬度映射到 Y (带弧度换算)
    const double sinLat = qSin(lat * M_PI / 180.0);
    const double y = (0.5 - qLn((1 + sinLat) / (1 - sinLat)) / (4 * M_PI)) * worldSize;

    return QPointF(x, y);
}

QPointF MBTilesTileSource::qgs2ll(const QPointF &qgs, quint8 zoomLevel) const
{
    const double tileWidth = this->tileSize();
    const double worldSize = tileWidth * qPow(2, zoomLevel);

    // X 反推经度
    const double lon = (qgs.x() / worldSize) * 360.0 - 180.0;
    // Y 反推纬度
    const double n = M_PI - 2.0 * M_PI * qgs.y() / worldSize;
    const double lat = 180.0 / M_PI * qAtan(0.5 * (qExp(n) - qExp(-n)));

    return QPointF(lon, lat);
}

quint64 MBTilesTileSource::tilesOnZoomLevel(quint8 zoomLevel) const
{
    return qPow(4, zoomLevel);
}

quint16 MBTilesTileSource::tileSize() const
{
    return 256;
}

quint8 MBTilesTileSource::minZoomLevel(QPointF ll)
{
    Q_UNUSED(ll)
    return m_minZoom;   //由 init() 从 metadata 读取
}

quint8 MBTilesTileSource::maxZoomLevel(QPointF ll)
{
    Q_UNUSED(ll)
    return m_maxZoom;   //由 init() 从 metadata 读取
}

QString MBTilesTileSource::name() const
{
    return "MBTilesSource";
}

QString MBTilesTileSource::tileFileExtension() const
{
    return "png";
}

// --- 核心数据库读取 ---

void MBTilesTileSource::fetchTile(quint32 x, quint32 y, quint8 z)
{
    if (!m_db.isOpen())
    {
        this->deliverPlaceholder(x, y, z);
        return;
    }

    // MBTiles 的 Y 轴是 TMS 标准，需要翻转
    const quint32 tmsY = (quint32(1) << z) - 1u - y;

    QSqlQuery query(m_db);
    query.prepare(QString("SELECT tile_data FROM tiles "
                          "WHERE zoom_level = ? AND %1 = ? AND tile_row = ?")
                  .arg(m_tileColumnName));
    query.addBindValue(static_cast<int>(z));
    query.addBindValue(static_cast<qlonglong>(x));
    query.addBindValue(static_cast<qlonglong>(tmsY));

    if (query.exec() && query.next())
    {
        const QByteArray data = query.value(0).toByteArray();

        QImage *img = new QImage();

        if (img->loadFromData(data))
        {
            // 成功读取，交给基类进行缓存和渲染准备
            this->prepareNewlyReceivedTile(x, y, z, img);
            return;
        }

        qDebug() << "瓦片数据解不开:" << z << x << y << "大小" << data.size();
        delete img;
    }
    else if (query.lastError().isValid())
    {
        qDebug() << "查询瓦片失败:" << query.lastError().text();
    }

    this->deliverPlaceholder(x, y, z);
}

void MBTilesTileSource::deliverPlaceholder(quint32 x, quint32 y, quint8 z)
{
    /*
      这里刻意用 prepareRetrievedTile 而不是 prepareNewlyReceivedTile：
      后者会把图写进磁盘缓存并保留 7 天，于是"这次没取到"被固化，
      之后即使数据可用、或者换了文件，那一格仍然是空白。
      占位图只在本次交给客户端，不进任何缓存。
    */
    QImage *blank = new QImage(this->tileSize(), this->tileSize(), QImage::Format_ARGB32);
    blank->fill(Qt::transparent);

    this->prepareRetrievedTile(x, y, z, blank);
}
