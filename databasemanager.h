#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QObject>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include "cloudmusicapi.h"

class DatabaseManager : public QObject
{
    Q_OBJECT
public:
    static DatabaseManager* instance();

    bool initDatabase();//初始化表

    //收藏夹功能
    bool addFavourite(const CloudSong &song);   //添加红心
    bool removeFavourite(long long songId);//取消红心
    bool isFavourite(long long songId);    //检查是否红心
    QList<CloudSong> getAllFavourite();         //获取所有红心歌曲

private:
    explicit DatabaseManager(QObject *parent = nullptr);
    QSqlDatabase m_db;
};

#endif // DATABASEMANAGER_H
