#ifndef CLOUDMUSICAPI_H
#define CLOUDMUSICAPI_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QList>
#include "CloudSong.h"
#include <QString>
#include <QJsonObject>
#include <QList>
#include <QSettings>
#define BASE_URL "http://localhost:3000"

class CloudMusicApi : public QObject
{
    Q_OBJECT
public:
    static CloudMusicApi* instance();//单例模式的入口函数，保证整个程序只有一个CloudMusicApi实例

    void searchSong(const QString &keyword, int page = 1);//外部业务接口，搜索音乐
    void getLyric(long long songId);//用歌曲ID去获取歌词
    void getSongUrl(long long songId);//获取真是音频流地址

    void getArtistAlbums(long long artistId);//获取歌手的所有专辑列表
    void getAlbumSongs(long long albumId);//获取某张专辑里的所有歌曲

    void getBanners();//获取轮播图
    void getPersonalizedPlaylists(int limit = 10);//获取每日推荐歌单

    void getPlaylistSongs(long long playlistId);//获取歌单歌曲

    void getPlaylistDetail(long long id);//歌单细节

    void getLoginQrKey();//获取扫码的key
    void getLogininQrImage(const QString &key);//用key换二维码
    void checkQrStatus(const QString &key);//检查有没有人扫码
    void setCookie(const QString &cookie){m_cookie = cookie;}//存入cookie
    QString getCookie() const {return m_cookie;}//读取cookie;

    void getLoginStatus();//获取当前登录状态和用户信息

    void getUserPlaylists(long long uid);//获取用户所有歌单

    void getLikelist(long long uid);//获取喜欢歌曲的id的列表
    void likeSong(long long songId, bool like = true);//喜欢/取消喜欢 一首歌曲

    void logout();//登出
    void loadLocalUser();

    void getMusicComments(long long songId);//获取歌曲评论
    void getSimiPlaylists(long long songId);//获取包含这首歌的歌单
    void getDailyRecommendSongs();// 获取每日推荐歌曲
    void createPlaylist(const QString &name); //创建新歌单接口
    void addOrRemoveTrack(const QString &op, long long playlistId, long long songId);//添加歌单

signals:
    void searchFinished(QList<CloudSong> songs, int totalCount, int currentPage);//搜索完成信号
    void searchError(QString errorMsg);//失败信号
    void lyricFetched(const QString &lrcText);//取到歌词的信号
    void songUrlFetched(const QString &realUrl);//拿到真实音频流之后发出的信号

    void artistAlbumsFetched(const QList<CloudAlbum> &albunms);//专辑列表获取完毕信号
    void albumSongsFetched(long long albumId, const QList<CloudSong> &songs);//某张专辑的歌曲获取完毕

    void bannersFetched(const QList<CloudBanner> &banners);
    void personalizedPlaylistFetched(const QList<CloudPlaylist> &playlists);

    void playlistSongsFetched(const QList<CloudSong> &song);

    void playlistDetailFetched(const CloudPlaylistDetail &detail);

    void qrKeyFetched(const QString &unikey);
    void qrImageFetched(const QString &bass64Img);
    //状态码800过期、801等待扫码、802待确认、803授权成功
    void qrStatusChecked(int code, const QString &message, const QString &cookie);

    void userInfoFetchecd(const QString &avatarUrl, const QString &nickname, long long userId);
    void userPlaylistsFetched(const QList<QJsonObject> &playlists);

    void likelistFetched(const QList<long long > &ids);//收到ID列表
    void songLikeStatus(long long songId, bool like);//操作成功之后的反馈信号

    void musicCommentsFetched(const QJsonObject &rootObj);
    void simiPlaylistsFetch(const QJsonArray &playlists);

    void dailyRecommendSongsFetched(const QList<CloudSong> &songs);
    void playlistCreated(bool success);//新歌单创建成功与否的信号
    void trackOpFinished(bool success, const QString &op, const QString &msg);//添加歌单信号

private:
    //单例模式的核心机制，防止外部直接创建或销毁对象
    explicit CloudMusicApi(QObject *parent = nullptr);
    ~CloudMusicApi();

    QNetworkAccessManager *networkManager;

    QString m_cookie;
    QNetworkRequest buildRequest(const QString &urlStr);
};

#endif // CLOUDMUSICAPI_H
