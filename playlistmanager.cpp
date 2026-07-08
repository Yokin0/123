#include "playlistmanager.h"
#include "audioplayermanager.h"
#include <QRandomGenerator>
#include "databasemanager.h"

PlaylistManager* PlaylistManager::instance(){
    static PlaylistManager ins;
    return &ins;
}

PlaylistManager::PlaylistManager(QObject *parent)
    : QObject{parent}
{}

void PlaylistManager::setPlaylist(const QList<CloudSong> &list)
{
    m_playlist = list;
    m_currentIndex = -1;
}

void PlaylistManager::playIndex(int index)
{
    if(m_playlist.isEmpty() || index<0 ||index >=m_playlist.size()) return;

    m_currentIndex = index;
    const CloudSong &song = m_playlist[m_currentIndex];

    //查数据库并更新收藏图标
    int idToQuery = song.id;
    bool isFav = DatabaseManager::instance()->isFavourite(idToQuery);
    emit songFavouritedStatusChanged(isFav);
    //发信号更新UI
    emit trackChanged(m_currentIndex, song);

}

void PlaylistManager::next(bool isAutoPlay)
{
    if(m_playlist.isEmpty() || m_currentIndex == -1) return;
    int nextRow = m_currentIndex;

    switch (m_currentMode) {
    case SingleLoop:
        if(!isAutoPlay){
            nextRow = (m_currentIndex+1)%m_playlist.size();
        }
        break;
    case RandomPlay:
        nextRow = QRandomGenerator::global()->bounded(m_playlist.size());
        break;
    case ListLoop:
    default:
        nextRow = (m_currentIndex+1)%m_playlist.size();
    }
    playIndex(nextRow);
}

void PlaylistManager::prev()
{
    if(m_playlist.isEmpty() || m_currentIndex == -1) return;
    int prevRow = (m_currentIndex - 1 + m_playlist.size())% m_playlist.size();
    playIndex(prevRow);
}

void PlaylistManager::toggleMode(){
    if(m_currentMode == ListLoop) m_currentMode = SingleLoop;
    else if(m_currentMode == SingleLoop) m_currentMode = RandomPlay;
    else m_currentMode = ListLoop;

    emit modeChanged(m_currentMode);
}

const CloudSong* PlaylistManager::getCurrentSong() const
{
    if(m_currentIndex < 0 || m_currentIndex >= m_playlist.size())
    {
        return nullptr;
    }
    return &m_playlist[m_currentIndex];
}

const QList<CloudSong>& PlaylistManager::getPlaylist() const{
    return m_playlist;
}
