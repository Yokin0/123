#ifndef PLAYLISTMANAGER_H
#define PLAYLISTMANAGER_H

#include <QObject>
#include <QList>
#include "cloudmusicapi.h"

class PlaylistManager : public QObject
{
    Q_OBJECT
public:
    enum PlayMode{
        ListLoop,
        SingleLoop,
        RandomPlay
    };

    static PlaylistManager* instance();

    void setPlaylist(const QList<CloudSong> &list);  //当前播放列表
    void playIndex(int index);                      //指定播放第几首
    void next(bool isAutoPlay = false);             //下一首
    void prev();                                    //上一首
    void toggleMode();                              //切换播放模式
    PlayMode currentMode() const;
    const QList<CloudSong>& getPlaylist() const; //拿到当前的播放列表

    const CloudSong* getCurrentSong() const;//返回当前歌曲的指针
signals:
    void trackChanged(int row, const CloudSong &song);
    void modeChanged(PlayMode newMode);
    void songFavouritedStatusChanged(bool isFavourite);
private:
    explicit PlaylistManager(QObject *parent = nullptr);

    QList<CloudSong> m_playlist;
    int m_currentIndex = -1;
    PlayMode m_currentMode = ListLoop;
};

#endif // PLAYLISTMANAGER_H
