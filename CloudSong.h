#ifndef CLOUDSONG_H
#define CLOUDSONG_H

#include<QString>

struct CloudSong
{
    long long id;
    QString name;
    QString artist;
    QString album;
    QString playUrl;
    QString coverUrl;
    long long artistId;
    long long albumId;
};


struct CloudAlbum{
    long long id;
    QString name;
    QString picUrl;
};

struct CloudBanner
{
    QString imageUrl;//图片直链
    int targetId;//点击跳转的目标Id
};

struct CloudPlaylist
{
    long long id;//歌单ID
    QString name;//歌单标题
    QString picUrl;//封面图
    long long playCount;//播放量
};

struct CloudPlaylistDetail {
    long long id;
    QString name;
    QString coverImgUrl;
    QString creatorName;
    QString description;
    QString tags;
    long long playCount;
    long long trackCount;
};

#endif // CLOUDSONG_H
