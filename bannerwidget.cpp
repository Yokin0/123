#include "bannerwidget.h"
#include <QNetworkReply>
#include <QMouseEvent>

BannerWidget::BannerWidget(QWidget *parent)
    : QWidget(parent),m_currentIndex(0),m_nam(new QNetworkAccessManager(this))
{
    //固定高度，宽度随窗口拉伸
    setFixedHeight(220);
    setCursor(Qt::PointingHandCursor);

    //初始化三个label
    m_leftLabel = new QLabel(this);
    m_rightLabel = new QLabel(this);
    m_centerLabel = new QLabel(this);

    //设置图片自动缩放拉伸
    QString style = "background-color:#333333;border-radius:10px;";
    m_leftLabel->setStyleSheet(style);
    m_leftLabel->setScaledContents(true);

    m_rightLabel->setStyleSheet(style);
    m_rightLabel->setScaledContents(true);

    m_centerLabel->setStyleSheet(style);
    m_centerLabel->setScaledContents(true);

    m_animGroup = new QParallelAnimationGroup(this);

    //初始化定时器，每4秒轮播一次
    m_timer = new QTimer(this);
    connect(m_timer,&QTimer::timeout,this,&BannerWidget::nextBanner);
}

void BannerWidget::setBanners(const QList<CloudBanner> &banners)
{
    m_banners = banners;
    m_pixmaps.clear();
    //先用空的QPixmap占位
    for(int i = 0;i<banners.size();++i)
    {
        m_pixmaps.append(QPixmap());
    }
    m_currentIndex = 0;
    downloadImages();
}

void BannerWidget::downloadImages()
{
    for(int i=0;i<m_banners.size();++i)
    {
        QString url = m_banners[i].imageUrl + "?param=600y220";
        QNetworkReply *reply=m_nam->get(QNetworkRequest(QUrl(url)));

        connect(reply,&QNetworkReply::finished,this,[=]{
            if(reply->error() == QNetworkReply::NoError){
                QPixmap pix;
                pix.loadFromData(reply->readAll());
                m_pixmaps[i] = pix;//存入对应索引

                if(i<=2) updateUI();
            }
            reply->deleteLater();
        });
    }
    if(!m_banners.isEmpty()){
        m_timer->start(4000);
    }
}

void BannerWidget::mouseReleaseEvent(QMouseEvent *event)
{
    if(m_pixmaps.isEmpty()) return;

    int x = event -> pos().x();
    int w = width();

    if(x < w * 0.225){
        prevBanner();
    }else if (x > w * 0.775){
        nextBanner();
    }else{
        qDebug()<<"点击了主图，目标ID："<<m_banners[m_currentIndex].targetId;
    }
}

void BannerWidget::nextBanner()
{
    if(m_banners.isEmpty())return;
    m_timer->start(4000);//重新计时，避免点完立刻自动切换
    m_currentIndex = (m_currentIndex + 1) % m_banners.size();

    //交换标签指针
    QLabel *temp = m_leftLabel;
    m_leftLabel = m_centerLabel;
    m_centerLabel = m_rightLabel;
    m_rightLabel = temp;

    int rightIndex = (m_currentIndex + 1) % m_pixmaps.size();
    if(!m_pixmaps[rightIndex].isNull()) m_rightLabel->setPixmap(m_pixmaps[rightIndex]);

    startAnimation();
}

void BannerWidget::prevBanner()
{
    if(m_pixmaps.isEmpty()) return;

    m_timer ->start(4000);
    m_currentIndex = (m_currentIndex-1+m_pixmaps.size()) % m_pixmaps.size();
    //反向交换指针
    QLabel *temp = m_rightLabel;
    m_rightLabel = m_centerLabel;
    m_centerLabel = m_leftLabel;
    m_leftLabel = temp;

    int leftIndex = (m_currentIndex - 1 + m_pixmaps.size()) % m_pixmaps.size();
    if(!m_pixmaps[leftIndex].isNull()) m_leftLabel->setPixmap(m_pixmaps[leftIndex]);

    startAnimation();
}
//切换的并行动画组
void BannerWidget::startAnimation()
{
    m_animGroup->stop();
    m_animGroup->clear();

    m_centerLabel->raise();
    m_leftLabel->lower();
    m_rightLabel->lower();

    int w = width();
    int h = height();
    int centerW = w * 0.55;
    int centerH = h;
    int centerX = (w - centerW)/2;
    int centerY = 0;
    int sideW = w * 0.45;
    int sideH = h * 0.85;
    int sideY = (h - sideH)/2;

    QRect leftRect(0,sideY,sideW,sideH);
    QRect centerRect(centerX, centerY, centerW, centerH);
    QRect rightrRect(w - sideW, sideY, sideW, sideH);

    QPropertyAnimation *anim1=new QPropertyAnimation(m_leftLabel,"geometry");
    anim1->setDuration(400);
    anim1->setEndValue(leftRect);
    anim1->setEasingCurve(QEasingCurve::InOutQuad);

    QPropertyAnimation *anim2=new QPropertyAnimation(m_centerLabel,"geometry");
    anim2->setDuration(400);
    anim2->setEndValue(centerRect);
    anim2->setEasingCurve(QEasingCurve::InOutQuad);

    QPropertyAnimation *anim3=new QPropertyAnimation(m_rightLabel,"geometry");
    anim3->setDuration(400);
    anim3->setEndValue(rightrRect);
    anim3->setEasingCurve(QEasingCurve::InOutQuad);

    m_animGroup->addAnimation(anim1);
    m_animGroup->addAnimation(anim2);
    m_animGroup->addAnimation(anim3);

    m_animGroup->start();

}

void BannerWidget::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    updateUI();
}

void BannerWidget::updateUI()
{
    if(m_pixmaps.isEmpty() || width()<100   ) return;
    m_animGroup->stop();

    int total = m_pixmaps.size();
    //计算索引
    int leftIndex = (m_currentIndex - 1 + total ) % total;
    int rightIndex = (m_currentIndex + 1 ) % total;

    //填充图片
    if(!m_pixmaps[leftIndex].isNull()) m_leftLabel->setPixmap(m_pixmaps[leftIndex]);
    if(!m_pixmaps[m_currentIndex].isNull()) m_centerLabel->setPixmap(m_pixmaps[m_currentIndex]);
    if(!m_pixmaps[rightIndex].isNull()) m_rightLabel->setPixmap(m_pixmaps[rightIndex]);

    //图层优先级
    m_centerLabel->raise();
    m_leftLabel->lower();
    m_rightLabel->lower();

    //坐标计算
    int w = width();
    int h = height();

    //中间主图：最宽最高，居中显示
    int centerW = w*0.55;
    int centerH = h;
    int centerX = (w-centerW)/2;
    int centerY = 0;

    //两侧背景图
    int sideW = w*0.45;
    int sideH = h*0.85;
    int sideY = (h-sideH)/2;

    //设置几何位置
    m_leftLabel->setGeometry(0,sideY,sideW,sideH);
    m_rightLabel->setGeometry(w-sideW,sideY,sideW,sideH);
    m_centerLabel->setGeometry(centerX,centerY,centerW,centerH);

}
