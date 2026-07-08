#ifndef PLAYLISTDETAILPAGE_H
#define PLAYLISTDETAILPAGE_H

#include <QWidget>
#include <QScrollArea>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>

class PlaylistDetailPage : public QWidget
{
    Q_OBJECT
public:
    explicit PlaylistDetailPage(QWidget *parent = nullptr);

    // 1. 核心数据接口：灌入头部数据
    void setHeaderInfo(const QString &title, const QString &coverUrl, const QString &creator, const QString &desc, const QString &tags = "");

    // 2. 核心对接接口：把内部的表格暴露出去，供主窗口的 renderTable 使用
    QTableWidget* getSongTable() const;

    // 3. 动态撑开表格高度的方法
    void updateTableHeight(int songCount);

signals:
    // 专门往外发送“播放全部”被点击的信号
    void playAllClicked();

private:
    void initUI();

    // 内部封存的 UI 控件
    QLabel *m_lblCover;
    QLabel *m_lblTitle;
    QLabel *m_lblCreator;
    QLabel *m_lblDesc;
    QPushButton *m_btnPlayAll;
    QTableWidget *m_tableSongs;
};

#endif // PLAYLISTDETAILPAGE_H
