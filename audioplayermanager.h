#ifndef AUDIOPLAYERMANAGER_H
#define AUDIOPLAYERMANAGER_H

#include <QObject>
#include <QMediaPlayer>
#include <QAudioOutput>

class AudioPlayerManager : public QObject
{
    Q_OBJECT
public:
    static AudioPlayerManager* instance();

    // 控制接口
    void playSong(const QString &url);
    void pause();
    void play();
    void togglePlayPause(); // 一键切换播放/暂停
    void setVolume(float volume);
    void setPosition(qint64 position);

    // 状态获取接口
    qint64 getDuration() const;
    bool isPlaying() const;

signals:
    // 向外发射的信号
    void positionChanged(qint64 position);
    void durationChanged(qint64 duration);
    void stateChanged(bool isPlaying);
    void needNextTrack(); // 自动切歌信号

private:
    explicit AudioPlayerManager(QObject *parent = nullptr);
    QMediaPlayer *m_player;
    QAudioOutput *m_audioOutput;
};

#endif // AUDIOPLAYERMANAGER_H
