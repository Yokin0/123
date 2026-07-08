#include "databasemanager.h"
#include <QDebug>
#include <QStandardPaths>
#include <QDir>

DatabaseManager* DatabaseManager::instance()
{
    static DatabaseManager ins;
    return &ins;
}
DatabaseManager::DatabaseManager(QObject *parent)
    : QObject{parent}
{
    //使用QSLite引擎
    m_db = QSqlDatabase::addDatabase("QSQLITE");

    //数据库文件，放在当前目录下
    QString dbPath = QDir::currentPath()+"/music_player.db";
    m_db.setDatabaseName(dbPath);
}

bool DatabaseManager::initDatabase()
{
    if(!m_db.open())
    {
        qDebug()<<"数据库打开失败："<<m_db.lastError().text();
        return false;
    }

    QSqlQuery query;
    //建表，如果不存在favourite表，就创建它
    QString createTableSql=R"(
        CREATE TABLE IF NOT EXISTS favourite(
            id TEXT PRIMARY KEY,
            name TEXT,
            artist TEXT,
            album TEXT,
            cover_url TEXT,
            play_url TEXT
        )
    )";

    if(!query.exec(createTableSql)){
        qDebug()<<"建表失败"<<query.lastError().text();
        return false;
    }
    qDebug()<<"本地数据库初始化成功！";
    return true;
}

bool DatabaseManager::addFavourite(const CloudSong &song)
{
    QSqlQuery query;
    query.prepare("INSERT OR REPLACE INTO favourite (id, name, artist, album, cover_url, play_url)"
                  "VALUES (:id, :name, :artist, :album, :cover_url, :play_url)");
    query.bindValue(":id", song.id);
    query.bindValue(":name",song.name);
    query.bindValue(":artist", song.artist);
    query.bindValue(":album", song.album);
    query.bindValue(":cover_url", song.coverUrl);
    query.bindValue(":play_url", song.playUrl);

    if(!query.exec()){
        qDebug()<<"收藏失败:"<<query.lastError().text();
        return false;
    }
    return true;
}

bool DatabaseManager::removeFavourite(long long songId)
{
    QSqlQuery query;
    query.prepare("DELETE FROM favourite WHERE id = :id");
    query.bindValue(":id", songId);
    return query.exec();
}

bool DatabaseManager::isFavourite(long long songId)
{
    QSqlQuery query;
    query.prepare("SELECT id FROM favourite WHERE id = :id");
    query.bindValue(":id", songId);

    if(query.exec() && query.next() )
    {
        return true;
    }
    return false;
}

QList<CloudSong> DatabaseManager::getAllFavourite()
{
    QList<CloudSong> list;
    QSqlQuery query("SELECT id, name, artist, album, cover_url, play_url FROM favourite");

    while(query.next())
    {
        CloudSong song;
        song.id = query.value("id").toLongLong();
        song.name = query.value("name").toString();
        song.artist = query.value("artist").toString();
        song.album = query.value("album").toString();
        song.coverUrl = query.value("cover_url").toString();
        song.playUrl = query.value("play_url").toString();
        list.append(song);
    }
    return list;
}
