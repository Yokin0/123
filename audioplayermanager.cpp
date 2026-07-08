#include "audioplayermanager.h"

AudioPlayerManager* AudioPlayerManager::instance()
{
    static AudioPlayerManager ins;
    return &ins;
}

AudioPlayerManager::AudioPlayerManager(QObject *parent) : QObject(parent)
{
    m_player = new QMediaPlayer(this);
    m_audioOutput = new QAudioOutput(this);
    m_player->setAudioOutput(m_audioOutput);

    // 默认音量
    m_audioOutput->setVolume(0.3f);

    // 转发内部信号给 UI
    connect(m_player, &QMediaPlayer::positionChanged, this, &AudioPlayerManager::positionChanged);
    connect(m_player, &QMediaPlayer::durationChanged, this, &AudioPlayerManager::durationChanged);

    // 状态改变：把底层的复杂状态精简为布尔值发给 UI
    connect(m_player, &QMediaPlayer::playbackStateChanged, this, [=](QMediaPlayer::PlaybackState state){
        emit stateChanged(state == QMediaPlayer::PlayingState);
    });

    // 核心探针：播完时触发切歌
    connect(m_player, &QMediaPlayer::mediaStatusChanged, this, [=](QMediaPlayer::MediaStatus status){
        if (status == QMediaPlayer::EndOfMedia) {
            emit needNextTrack();
        }
    });
}

// ================= API 实现 =================
void AudioPlayerManager::playSong(const QString &url) {
    m_player->setSource(QUrl(url));
    m_player->play();
}
void AudioPlayerManager::pause() { m_player->pause(); }
void AudioPlayerManager::play() { m_player->play(); }
void AudioPlayerManager::togglePlayPause() {
    if (isPlaying()) m_player->pause();
    else m_player->play();
}
void AudioPlayerManager::setVolume(float volume) { m_audioOutput->setVolume(volume); }
void AudioPlayerManager::setPosition(qint64 position) { m_player->setPosition(position); }
qint64 AudioPlayerManager::getDuration() const { return m_player->duration(); }
bool AudioPlayerManager::isPlaying() const { return m_player->playbackState() == QMediaPlayer::PlayingState; }
