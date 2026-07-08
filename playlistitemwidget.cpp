#include "playlistitemwidget.h"
#include <QNetworkReply>
#include <QMouseEvent>
#include <QHBoxLayout>

PlaylistItemWidget::PlaylistItemWidget(QWidget *parent)
    : QWidget(parent),m_nam(new QNetworkAccessManager(this))
{
    //固定图片大小
    setFixedSize(140,190);
    setCursor(Qt::PointingHandCursor);//鼠标移上去变小手

    //主垂直布局
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0,0,0,0);
    mainLayout->setSpacing(5);//图和文字之间的间距

    //封面图
    m_coverLabel = new QLabel(this);
    m_coverLabel -> setFixedSize(140,140);
    m_coverLabel -> setStyleSheet("background-color:#e0e0e0; border-radius:8 px;");
    m_coverLabel -> setScaledContents(true);//图片自动缩放填满

    //播放量遮罩
    m_playCountLabel= new QLabel(m_coverLabel);
    m_playCountLabel -> setStyleSheet("color:white;background-color:rgba(0,0,0,100);"
                                    "border-radius:4px;padding:2px 4px;");

    //封面图内部布局
    QHBoxLayout *coverLayout = new QHBoxLayout(m_coverLabel);
    coverLayout->setContentsMargins(0,4,4,0);
    coverLayout->addWidget(m_playCountLabel,0,Qt::AlignTop | Qt::AlignRight);

    //底部标题
    m_titleLabel = new QLabel(this);
    m_titleLabel ->setWordWrap(true);//自动换行
    m_titleLabel->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    m_titleLabel->setFixedHeight(40);//给两行文字留高度
    m_titleLabel->setStyleSheet("color: #333333; font-size:13px");

    mainLayout->addWidget(m_coverLabel);
    mainLayout->addWidget(m_titleLabel);
}
//格式化播放量
QString PlaylistItemWidget::formatPlayCount(long long count)
{
    if(count >= 100000000){
        return QString::number(count/100000000.0,'f',1)+"亿";
    }else if(count>=10000){
        return QString::number(count/10000.0,'f',1)+"万";
    }
    return QString::number(count);
}
//数据注入与图片下载
void PlaylistItemWidget::setPlaylistData(const CloudPlaylist &data)
{
    m_data= data;
    m_titleLabel->setText(data.name);
    m_playCountLabel->setText("▷ " + formatPlayCount(data.playCount));

    QString thumbUrl = data.picUrl + "?param = 140y140";
    QUrl url = thumbUrl;
    QNetworkReply *reply = m_nam->get(QNetworkRequest(url));
    connect(reply, &QNetworkReply::finished,this,[=](){
        if(reply->error() == QNetworkReply::NoError){
            QPixmap pix;
            pix.loadFromData(reply->readAll());
            m_coverLabel->setPixmap(pix);
        }
        reply->deleteLater();
    });
}

void PlaylistItemWidget::mouseReleaseEvent(QMouseEvent *event)
{
    if(event->button() == Qt::LeftButton)
    {
        emit clicked(m_data.id);
    }
    QWidget::mouseReleaseEvent(event);
}
