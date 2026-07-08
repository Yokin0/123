#ifndef LYRICDETAILPAGE_H
#define LYRICDETAILPAGE_H

#include <QWidget>
#include <QLabel>
#include <QListWidget>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonDocument>
#include "playlistmanager.h"

class LyricDetailPage : public QWidget
{
    Q_OBJECT
public:
    explicit LyricDetailPage(QWidget *parent = nullptr);
    ~LyricDetailPage();

private:
    void setupUI();
    void initConnections();

    //上半部分：左边封面信息+右边独立歌词
    QLabel *m_coverLabel;   //封面
    QLabel *m_titleLabel;   //歌名
    QLabel *m_artistLabel;  //歌手
    QLabel *m_albumLabel;   //专辑
    QListWidget *m_lyricList;   //歌词滚动区

    //下半部分
    QListWidget *m_commentContainer; //评论区
    QVBoxLayout *m_commentLayout;//动态增加评论的垂直布局

    QWidget *m_recommendWidget;//歌单推荐
    QVBoxLayout *m_recommendLayout;//动态增加歌单的垂直布局

signals:
    void playlistClicked(long long playlistId);
};

#endif // LYRICDETAILPAGE_H
