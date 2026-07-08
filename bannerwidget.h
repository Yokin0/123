#ifndef BANNERWIDGET_H
#define BANNERWIDGET_H

#include <QWidget>
#include <QLabel>
#include <QTimer>
#include <QNetworkAccessManager>
#include <QPropertyAnimation>
#include <QParallelAnimationGroup>
#include "CloudSong.h"

class BannerWidget : public QWidget
{
    Q_OBJECT
public:
    explicit BannerWidget(QWidget *parent = nullptr);
    //接收外部传来的轮播图数据
    void setBanners(const QList<CloudBanner> &banners);

protected:
    void resizeEvent(QResizeEvent *event) override;

    void mouseReleaseEvent(QMouseEvent *event) override;

private slots:
    void nextBanner();
    void prevBanner();

private:
    QList<CloudBanner> m_banners;
    QList<QPixmap> m_pixmaps;//缓存下载好的图片

    int m_currentIndex;//正中间的图片索引
    QTimer *m_timer;//自动轮播计时器

    QLabel *m_leftLabel;
    QLabel *m_rightLabel;
    QLabel *m_centerLabel;

    QNetworkAccessManager *m_nam;//图片下载器
    QParallelAnimationGroup *m_animGroup;//动画组

    void updateUI();//根据当前索引，更新三张图片的显示
    void downloadImages();//触发图片下载器
    void startAnimation(); //平滑动画的核心函数
signals:
};

#endif // BANNERWIDGET_H
