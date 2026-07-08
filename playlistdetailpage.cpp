#include "playlistdetailpage.h"
#include <QHeaderView>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QPixmap>

PlaylistDetailPage::PlaylistDetailPage(QWidget *parent) : QWidget(parent)
{
    initUI();
}

void PlaylistDetailPage::initUI()
{
    // ==========================================
    // 全局滚动架构（完全封装在组件内部）
    // ==========================================
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    QScrollArea *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    mainLayout->addWidget(scrollArea);

    QWidget *scrollContent = new QWidget(scrollArea);
    QVBoxLayout *scrollLayout = new QVBoxLayout(scrollContent);
    // 预留 40px 真空区给未来的全局导航栏
    scrollLayout->setContentsMargins(20, 40, 20, 20);
    scrollLayout->setSpacing(20);

    // ==========================================
    // 头部区域 (Cover, Title, Desc, PlayBtn)
    // ==========================================
    QWidget *headerWidget = new QWidget(scrollContent);
    QHBoxLayout *headerLayout = new QHBoxLayout(headerWidget);
    headerLayout->setContentsMargins(0, 0, 0, 0);
    headerLayout->setSpacing(25);

    m_lblCover = new QLabel(headerWidget);
    m_lblCover->setFixedSize(180, 180);
    m_lblCover->setStyleSheet("background-color: #222; border-radius: 12px;");
    m_lblCover->setScaledContents(true);
    headerLayout->addWidget(m_lblCover);

    QVBoxLayout *infoLayout = new QVBoxLayout();
    infoLayout->setAlignment(Qt::AlignTop);
    infoLayout->setSpacing(12);

    m_lblTitle = new QLabel("歌单标题", headerWidget);
    m_lblTitle->setStyleSheet("font-size: 24px; font-weight: bold;");
    infoLayout->addWidget(m_lblTitle);

    m_lblCreator = new QLabel("创建者信息", headerWidget);
    m_lblCreator->setStyleSheet("color: #666; font-size: 13px;");
    infoLayout->addWidget(m_lblCreator);

    m_btnPlayAll = new QPushButton("▶ 播放全部", headerWidget);
    m_btnPlayAll->setStyleSheet(
        "QPushButton { background-color: #EC4141; color: white; border-radius: 16px; padding: 8px 20px; font-size: 14px; font-weight: bold; border: none; }"
        "QPushButton:hover { background-color: #D73535; }"
        );
    m_btnPlayAll->setCursor(Qt::PointingHandCursor);
    m_btnPlayAll->setFixedSize(120, 32);

    // 🚨 内部消化点击事件，转化为对外抛出的信号
    connect(m_btnPlayAll, &QPushButton::clicked, this, &PlaylistDetailPage::playAllClicked);

    QHBoxLayout *btnLayout = new QHBoxLayout();
    btnLayout->setAlignment(Qt::AlignLeft);
    btnLayout->addWidget(m_btnPlayAll);
    infoLayout->addLayout(btnLayout);

    m_lblDesc = new QLabel("简介：", headerWidget);
    m_lblDesc->setStyleSheet("color: #888; font-size: 13px; line-height: 1.5;");
    m_lblDesc->setWordWrap(true);
    infoLayout->addWidget(m_lblDesc);
    infoLayout->addStretch();

    headerLayout->addLayout(infoLayout);
    headerLayout->setStretch(1, 1);
    scrollLayout->addWidget(headerWidget);

    // ==========================================
    // 底部表格区域
    // ==========================================
    m_tableSongs = new QTableWidget(scrollContent);
    m_tableSongs->setColumnCount(4);
    m_tableSongs->setHorizontalHeaderLabels({"操作","标题","歌手","专辑"});
    m_tableSongs->setColumnWidth(0, 45);
    m_tableSongs->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
    m_tableSongs->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_tableSongs->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_tableSongs->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);

    m_tableSongs->verticalHeader()->setDefaultSectionSize(40);
    m_tableSongs->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableSongs->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_tableSongs->verticalHeader()->setVisible(false);
    m_tableSongs->setShowGrid(false);
    m_tableSongs->setFocusPolicy(Qt::NoFocus);

    // 🚨 核心封印术：废掉表格自带的滚动条
    m_tableSongs->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_tableSongs->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    scrollLayout->addWidget(m_tableSongs);
    scrollArea->setWidget(scrollContent);
}

void PlaylistDetailPage::setHeaderInfo(const QString &title, const QString &coverUrl, const QString &creator, const QString &desc, const QString &tags)
{
    m_lblTitle->setText(title);
    m_lblCreator->setText(QString("👤 %1  |  标签: %2").arg(creator, tags));

    QString cleanDesc = desc;
    cleanDesc.replace("\n", " ");
    if(cleanDesc.length() > 60) cleanDesc = cleanDesc.left(60) + "...";
    m_lblDesc->setText(QString("简介：%1").arg(cleanDesc));

    if(!coverUrl.isEmpty()) {
        QNetworkAccessManager *tempNam = new QNetworkAccessManager(this);
        QNetworkReply *reply = tempNam->get(QNetworkRequest(QUrl(coverUrl + "?param=300y300")));
        connect(reply, &QNetworkReply::finished, this, [=](){
            if(reply->error() == QNetworkReply::NoError){
                QPixmap pix;
                pix.loadFromData(reply->readAll());
                m_lblCover->setPixmap(pix);
            }
            reply->deleteLater();
            tempNam->deleteLater();
        });
    }
}

QTableWidget* PlaylistDetailPage::getSongTable() const
{
    return m_tableSongs; // 把内部的表格借出去用
}

void PlaylistDetailPage::updateTableHeight(int songCount)
{
    int headerHeight = m_tableSongs->horizontalHeader()->height();
    if (headerHeight < 20) headerHeight = 40;
    int totalTableHeight = headerHeight + (songCount * 40);
    m_tableSongs->setFixedHeight(totalTableHeight + 20); // +20留白
}
