#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "CloudSong.h"
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QTableWidgetItem>
#include <QNetworkAccessManager>
#include "lrcparser.h"
#include <QAudioOutput>
#include "audioplayermanager.h"
#include <QSlider>
#include <QTimer>
#include <QEvent>
#include <QGridLayout>
#include <QPushButton >
#include "playlistitemwidget.h"
#include "bannerwidget.h"
#include "playlistdetailpage.h"
#include <QStack>
#include <QSet>
#include <QTreeWidget>
#include "lyricdetailpage.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_btnSearch_clicked();//搜索歌曲

    void on_tableSongs_cellDoubleClicked(int row, int column);

private:
    Ui::MainWindow *ui;

    QString formatTime(qint64 ms);//时间格式转换函数
    void initPlayer();//装配播放器
    void initUI();//绘制表格和QSS换肤
    void initPlaylistHeaderUI();//初始化歌单表头信息
    void initConnections();//专门负责联通所有信号槽

    int currentPlayingRow = -1;//记录当前播放歌曲的行号
    long long m_currentSongId = 0;//当前正在播放歌曲的ID
    void playSong(int row);//播放

    void showArtistDetail(long long artistId, const QString &artistName);
    void renderTable( QTableWidget *targetTable,const QList<CloudSong> &list);

    QList<CloudSong> m_currentArtistList;//歌手详情数据

    QList<CloudSong> m_currentSearchList;//存放搜索列表数据
    QList<CloudSong> m_faovriteList;//存放收藏列表数据

    QGridLayout *m_playlistGridLayout;//推荐歌单的网格布局指针

    BannerWidget *m_bannerWidget;//轮播图控件

    QList<CloudSong> m_currentPlaylistSongs;//存放当前歌单的歌曲
    //歌单详情页
    PlaylistDetailPage *m_detailPage;
    QPoint m_dragPosition;//记录拖拽的相对起点
    //全局回退、前进按钮
    QPushButton *m_btnNavBack;
    QPushButton *m_btnNavForward;
    //按钮记忆塔
    QStack<int> m_backStack;
    QStack<int> m_forwardStack;
    //统一的路由调度
    void navigateTo(int pageIndex);
    void navigateToWidget(QWidget *widget);
    void updateNavButtionsState();//按钮变灰色/高亮

    QPushButton *m_btnLogin;//兼顾登录按钮和昵称
    QWidget *m_userInfoWidget;//承载头像和昵称的容器
    QLabel *m_labelAvatar;//圆形头像

    QSet<long long> m_likeSongIds;

    long long m_cloudLikedPlaylistId = 0;//我喜欢的音乐专属歌单ID
    long long m_currentUserId = 0;//记录当前登录用户的ID
    QList<QJsonObject> m_createdPlaylists;//存放我创建的歌单
    QList<QJsonObject> m_collectedPlaylists;//存放我收藏的歌单
    QTreeWidget *m_treePlaylists;//动态生成折叠树控件
    void renderPlaylistsTree();//画歌单树的函数
    LyricDetailPage *m_lyricDetailPage;

    //翻页系统
    QString m_currentSearchKeyword; // 记住当前搜的是啥，翻页时接着用
    int m_currentSearchPage = 1;    // 当前页码
    int m_totalSearchCount = 0;     // 总共有多少首歌

    QPushButton *m_btnPrevPage;     // 上一页按钮
    QPushButton *m_btnNextPage;     // 下一页按钮
    QLabel *m_lblPageInfo;          // 页码显示标签
protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;

};
#endif // MAINWINDOW_H
