#include "lyricdetailpage.h"
#include "lyriccontroller.h"
#include "audioplayermanager.h"
#include "cloudmusicapi.h"
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QPixmap>
#include <QDateTime>
#include <QPushButton>

LyricDetailPage::LyricDetailPage(QWidget *parent)
    : QWidget{parent}
{
    setupUI();
    initConnections();
}

LyricDetailPage::~LyricDetailPage(){};

void LyricDetailPage::setupUI()
{
    QVBoxLayout *pageLayout = new QVBoxLayout(this);
    pageLayout->setContentsMargins(0,0,0,0);

    //外层最大滚动区
    QScrollArea *mainScroll = new QScrollArea(this);
    mainScroll->setWidgetResizable(true);
    mainScroll->setFrameShape(QFrame::NoFrame);
    mainScroll->setStyleSheet("background-color: transparent");

    QWidget *scrollContent = new QWidget(mainScroll);
    QVBoxLayout *mainVLayout = new QVBoxLayout(scrollContent);
    mainVLayout->setContentsMargins(40,40,40,40);
    mainVLayout->setSpacing(60);

    //上半部分：封面+歌词
    QWidget *topWidget = new QWidget(scrollContent);
    topWidget->setMinimumHeight(450);
    QHBoxLayout *topLayout = new QHBoxLayout(topWidget);
    topLayout->setSpacing(60);
    //左侧：封面与歌曲信息
    QWidget *topLeftWidget = new QWidget(topWidget);
    topLeftWidget->setFixedWidth(350);
    QVBoxLayout *leftLayout = new QVBoxLayout(topLeftWidget);
    leftLayout->setAlignment(Qt::AlignTop | Qt::AlignHCenter);

    m_coverLabel = new QLabel(topLeftWidget);
    m_coverLabel->setFixedSize(280,280);
    m_coverLabel->setStyleSheet("background-color: #222; border-radius: 10px;");
    m_coverLabel->setScaledContents(true);

    m_titleLabel = new QLabel("暂无播放歌曲", topLeftWidget);
    m_titleLabel->setStyleSheet("font-size: 26px; font-weight: bold; color: #fff; margin-top: 20px;");
    m_titleLabel->setWordWrap(true);

    m_artistLabel = new QLabel("未知歌手", topLeftWidget);
    m_artistLabel->setStyleSheet("font-size: 16px; color: #b3b3b3; margin-top:10px;");

    m_albumLabel = new QLabel("未知专辑",topLeftWidget);
    m_albumLabel->setStyleSheet("font-size: 14px; color:#808080; margin-top:5px;");

    leftLayout->addWidget(m_coverLabel);
    leftLayout->addWidget(m_titleLabel);
    leftLayout->addWidget(m_artistLabel);
    leftLayout->addWidget(m_albumLabel);
    leftLayout->addStretch();

    //右侧：独立滚动歌词
    m_lyricList = new QListWidget(topWidget);
    m_lyricList->setFrameShape(QFrame::NoFrame);
    m_lyricList->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);//隐藏滚动条
    m_lyricList->setFocusPolicy(Qt::NoFocus);
    m_lyricList->setStyleSheet(
        "QListWidget { background-color: transparent; outline: none; border: none; }"
        "QListWidget::item { color: #808080; font-size: 16px; padding: 12px 0; background-color: transparent; }"
        "QListWidget::item:selected { color: #ffffff; font-size: 24px; font-weight: bold; background-color: transparent; }"
        "QListWidget::item:hover { color: #cccccc; background-color: transparent; }"
        );

    topLayout->addWidget(topLeftWidget);
    topLayout->addWidget(m_lyricList,1);

    //下半部分
    QWidget *bottomWidget = new QWidget(scrollContent);
    QHBoxLayout *bottomLayout = new QHBoxLayout(bottomWidget);
    bottomLayout->setSpacing(50);
    bottomLayout->setAlignment(Qt::AlignTop);
    //左侧评论区
    m_commentContainer = new QListWidget(bottomWidget);
    m_commentLayout = new QVBoxLayout(m_commentContainer);
    m_commentLayout->setContentsMargins(0,0,0,0);
    m_commentLayout->setSpacing(15);
    m_commentLayout->setAlignment(Qt::AlignTop);
    //右侧包含这首歌的歌单
    QWidget *rightRecommendArea = new QWidget(bottomWidget);
    rightRecommendArea->setFixedWidth(320);
    QVBoxLayout *rightAreaLayout = new QVBoxLayout(rightRecommendArea);
    rightAreaLayout->setContentsMargins(0,0,0,0);
    rightAreaLayout->setAlignment(Qt::AlignTop);

    QLabel *recommendTitle = new QLabel("包含这首歌的歌单",rightRecommendArea);
    recommendTitle->setStyleSheet("font-size: 18px; font-weight: bold; color: #fff; margin-bottom: 15px;");

    m_recommendWidget = new QWidget(rightRecommendArea);
    m_recommendLayout = new QVBoxLayout(m_recommendWidget);
    m_recommendLayout->setContentsMargins(0,0,0,0);
    m_recommendLayout->setSpacing(10);
    m_recommendLayout->setAlignment(Qt::AlignTop);

    rightAreaLayout->addWidget(recommendTitle);
    rightAreaLayout->addWidget(m_recommendWidget);

    bottomLayout->addWidget(m_commentContainer,1);
    bottomLayout->addWidget(rightRecommendArea);

    //组装
    mainVLayout->addWidget(topWidget);
    mainVLayout->addWidget(bottomWidget);

    mainScroll->setWidget(scrollContent);
    pageLayout->addWidget(mainScroll);
}

void LyricDetailPage::initConnections()
{
    //自动更换文本和封面
    connect(PlaylistManager::instance(), &PlaylistManager::trackChanged, this, [=](int row, const CloudSong &song){
        m_titleLabel->setText(song.name);
        m_artistLabel->setText(song.artist);
        m_albumLabel->setText(song.album);

        //清理旧评论区里面的控件
        QLayoutItem *child;
        while((child = m_commentLayout->takeAt(0)) != nullptr){
            if(child->widget()) delete child->widget();
            delete child;
        }
        //发起请求
        CloudMusicApi::instance()->getMusicComments(song.id);
        CloudMusicApi::instance()->getSimiPlaylists(song.id);
        //下载封面
        if(!song.coverUrl.isEmpty()){
            QNetworkAccessManager *tempNam = new QNetworkAccessManager(this);
            QNetworkReply *reply = tempNam->get(QNetworkRequest(QUrl(song.coverUrl)));
            connect(reply, &QNetworkReply::finished,this,[=](){
                if(reply->error() == QNetworkReply::NoError){
                    QPixmap pix;
                    if(pix.loadFromData(reply->readAll())){
                        m_coverLabel->setPixmap(pix.scaled(280,280,Qt::KeepAspectRatio,Qt::SmoothTransformation));
                    }
                }
                reply->deleteLater();
                tempNam->deleteLater();
            });
        }
    });

    //接受评论并渲染到列表
    connect(CloudMusicApi::instance(),&CloudMusicApi::musicCommentsFetched,this,[=](const QJsonObject &rootObj){
        //清空占位符
        QLayoutItem *child;
        while((child = m_commentLayout->takeAt(0))!=nullptr){
            if(child->widget()) delete child->widget();
            delete child;
        }
        QJsonArray hotList = rootObj["hotComments"].toArray();
        QJsonArray normalList = rootObj["comments"].toArray();
        //渲染精彩评论
        if(!hotList.isEmpty()){
            QLabel *title = new QLabel("精彩评论",m_commentContainer);
            title->setStyleSheet("font-size: 18px; font-weight: bold; color: #fff; margin-top: 10px;");
            m_commentLayout->addWidget(title);

            for(int i=0;i<hotList.size();++i){
                QJsonObject c=hotList[i].toObject();
                QLabel *lbl = new QLabel(m_commentContainer);
                lbl->setWordWrap(true);
                lbl->setText(QString("<font color='#FF4A4A'><b>%1</b></font> (👍 %2)<br><font color='#e6e6e6'>%3</font>")
                                 .arg(c["user"].toObject()["nickname"].toString()).arg(c["likedCount"].toInt()).arg(c["content"].toString()));
                lbl->setStyleSheet("padding: 12px 0; border-bottom: 1px solid rgba(255,255,255,0.05); font-size: 14px; line-height: 20px;");
                m_commentLayout->addWidget(lbl);
            }
        }

        //渲染最新评论
        if(!normalList.isEmpty()){
            QLabel *title = new QLabel("最新评论",m_commentContainer);
            title->setStyleSheet("font-size: 18px; font-weight: bold; color: #fff; margin-top: 25px;");
            m_commentLayout->addWidget(title);

            for(int i=0;i<normalList.size(); ++i){
                QJsonObject c = normalList[i].toObject();
                QLabel *lbl = new QLabel(m_commentContainer);
                lbl->setWordWrap(true);
                lbl->setText(QString("<font color='#A0A0A0'><b>%1</b></font><br><font color='#cccccc'>%2</font>")
                                 .arg(c["user"].toObject()["nickname"].toString()).arg(c["content"].toString()));
                lbl->setStyleSheet("padding: 12px 0; border-bottom: 1px solid rgba(255,255,255,0.03); font-size: 14px; line-height: 20px;");
                m_commentLayout->addWidget(lbl);
            }
        }
    });
    //接收推荐歌单数据并渲染到右下角
    connect(CloudMusicApi::instance(),&CloudMusicApi::simiPlaylistsFetch,this,[=](const QJsonArray &playlists){
        while(auto item = m_recommendLayout->takeAt(0)){
            if(item->widget()) delete item->widget();
            delete item;
        }
        if(playlists.isEmpty()){
            QLabel *emptyLabel = new QLabel("暂无包含此歌曲的推荐歌单",m_recommendWidget);
            emptyLabel->setStyleSheet("color: #666; font-size: 13px;");
            m_recommendLayout->addWidget(emptyLabel);
            return;
        }

        for(int i = 0;i<qMin(6,playlists.size());++i){
            QJsonObject plObj = playlists[i].toObject();
            QString name = plObj["name"].toString();
            long long playlistId = plObj["id"].toVariant().toLongLong();

            QPushButton *plBtn = new QPushButton("📻  " + name, m_recommendWidget);
            plBtn->setCursor(Qt::PointingHandCursor);
            plBtn->setStyleSheet(
                "QPushButton { color: #b3b3b3; font-size: 14px; text-align: left; padding: 10px; background: transparent; border: none; }"
                "QPushButton:hover { color: #ffffff; background-color: rgba(255,255,255,0.06); border-radius: 6px; }"
                );
            connect(plBtn, &QPushButton::clicked,this,[=](){
                emit playlistClicked(playlistId);
            });
            m_recommendLayout->addWidget(plBtn);
        }


        QVBoxLayout *layout = qobject_cast<QVBoxLayout*>(m_recommendWidget->layout());
        if(!layout) return;

        for(int i = 0;i<qMin(5,playlists.size());++i){
            QJsonObject plObj = playlists[i].toObject();
            QString name = plObj["name"].toString();
            QLabel *plLabel = new QLabel("🎵 " + name, m_recommendWidget);
            plLabel->setStyleSheet("color: #b3b3b3; font-size: 14px; padding: 5px;");
            plLabel->setWordWrap(true);
            layout->addWidget(plLabel);
        }
        layout->addStretch();
    });

    //清空并重置歌词
    connect(LyricController::instance(), &LyricController::clearUI,this,[=](const QString &msg){
        m_lyricList->clear();
        if(!msg.isEmpty()){
            QListWidgetItem *item = new QListWidgetItem(msg);
            item->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
            m_lyricList->addItem(item);
        }
    });
    //把解析好的歌词装填进列表
    connect(LyricController::instance(), &LyricController::lyricsReady,this,[=](const QMap<qint64,QString> &lyricsMap){
        m_lyricList->clear();
        for(auto it = lyricsMap.begin();it!=lyricsMap.end();++it){
            QListWidgetItem *item = new QListWidgetItem(it.value());
            item->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
            item->setData(Qt::UserRole, it.key());
            m_lyricList->addItem(item);
        }
    });
    //点击歌词跳转播放进度
    connect(m_lyricList, &QListWidget::itemClicked,this,[=](QListWidgetItem *item){
        qint64 targetTime = item->data(Qt::UserRole).toLongLong();
        AudioPlayerManager::instance()->setPosition(targetTime);
    });
    //高亮当前播放行
    connect(LyricController::instance(), &LyricController::currentLineChanged,this,[=](int targetRow){
        if(targetRow >= 0 && targetRow<m_lyricList->count()){
            m_lyricList->setCurrentRow(targetRow);
            m_lyricList->scrollToItem(m_lyricList->item(targetRow),QAbstractItemView::PositionAtCenter);
        }
    });
}
