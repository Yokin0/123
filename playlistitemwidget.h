#ifndef PLAYLISTITEMWIDGET_H
#define PLAYLISTITEMWIDGET_H

#include <QWidget>
#include <QLabel>
#include <QVBoxLayout>
#include <QNetworkAccessManager>
#include "CloudSong.h"

class PlaylistItemWidget : public QWidget
{
    Q_OBJECT
public:
    explicit PlaylistItemWidget(QWidget *parent = nullptr);
    //外部调用这个函数，把数据塞进来
    void setPlaylistData(const CloudPlaylist &data);

signals:
    //点击当前卡片时，发射待遇歌单ID的信号
    void clicked(long long playlistId);

protected:
    //重写鼠标事件。用于捕获点击
    void mouseReleaseEvent(QMouseEvent *event) override;
private:
    CloudPlaylist m_data;
    QLabel *m_coverLabel;//封面图
    QLabel *m_playCountLabel;//播放量遮罩
    QLabel *m_titleLabel;//底部标题

    QNetworkAccessManager *m_nam;//专属图片下载器

    QString formatPlayCount(long long count);//辅助函数，显示成xxx万
};

#endif // PLAYLISTITEMWIDGET_H
