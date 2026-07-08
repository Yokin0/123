#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "cloudmusicapi.h"
#include "ClickableLabel.h"
#include <QDebug>
#include <QNetworkReply>
#include <QPixmap>
#include <QMap>
#include <QTreeWidgetItem>
#include <QFile>
#include "volumecontroller.h"
#include "audioplayermanager.h"
#include "imagemanager.h"
#include "lyriccontroller.h"
#include "playlistmanager.h"
#include "databasemanager.h"
#include "playlistdetailpage.h"
#include "logindialog.h"
#include <QDirIterator>
#include <QDebug>
#include <QPainter>
#include <QPainterPath>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonDocument>
#include <QMenu>
#include <QAction>
#include "newplaylistdialog.h"
#include <QMessageBox>
#include <QTimer>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    //无边框窗口模式
    this->setWindowFlags(Qt::FramelessWindowHint|Qt::WindowShadeButtonHint|Qt::WindowMinimizeButtonHint);

    QFile styleFile(":/style.qss"); // 注意路径，如果是放在前缀为 / 的目录下就是这个
    if(styleFile.open(QFile::ReadOnly)) {
        QString qss = QLatin1String(styleFile.readAll());
        this->setStyleSheet(qss); // 给整个 MainWindow 穿上衣服
        styleFile.close();
    } else {
        qDebug() << "❌ 样式表加载失败，请检查 res.qrc 配置！";
    }

    initPlayer();
    initUI();
    initConnections();
    ui->listNavigation->setCurrentRow(4);

    // 1. 视觉上：让左侧导航栏默认高亮选中第一项（索引 0）
    ui->listNavigation->setCurrentRow(0);

    // 2. 逻辑上：把右侧的堆叠窗口切到“发现音乐”页（你代码里是索引 4）
    ui->stackedWidget->setCurrentIndex(4);

    // 3. 数据上：立刻发起网络请求，拉取轮播图和推荐歌单，告别白屏！
    CloudMusicApi::instance()->getBanners();
    CloudMusicApi::instance()->getPersonalizedPlaylists(10);
    CloudMusicApi::instance()->getLoginStatus();
    QTimer::singleShot(500, this, [=](){
        CloudMusicApi::instance()->loadLocalUser();
    });
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_btnSearch_clicked()
{
    QString keyword = ui->lineEditSearch->text().trimmed();//获取输入框里的文字，并使用trimmed()去掉首尾空格
    if(keyword.isEmpty()){
        return;
    }
    CloudMusicApi::instance()->searchSong(keyword);
}


void MainWindow::on_tableSongs_cellDoubleClicked(int row, int column)
{
    playSong(row);
}

void MainWindow::initPlayer()
{
}

void MainWindow::initUI()
{

    ui->statusbar->hide();
    //=================无边框自定义导航栏===================
    QWidget *topBarWidget = new QWidget(this);
    topBarWidget->setFixedHeight(60);
    topBarWidget->setStyleSheet("background-color:#EC4141");

    QHBoxLayout *topLayout = new QHBoxLayout(topBarWidget);
    topLayout->setContentsMargins(20,0,0,0);
    topLayout->setSpacing(15);

    //返回与前进按钮
    m_btnNavBack = new QPushButton("<",topBarWidget);
    m_btnNavForward = new QPushButton(">",topBarWidget);
    m_btnNavBack->setFixedSize(30,30);
    m_btnNavForward->setFixedSize(30,30);

    connect(m_btnNavBack,&QPushButton::clicked,this,[=]{
        if(m_backStack.isEmpty()) return;
        int currentIndex = ui->stackedWidget->currentIndex();
        m_forwardStack.push(currentIndex);//当前页面放入前进栈

        int prevPage = m_backStack.pop();//拿出上一个页面
        ui->stackedWidget->setCurrentIndex(prevPage);
        updateNavButtionsState();
    });

    connect(m_btnNavForward,&QPushButton::clicked,this,[=](){
        if(m_forwardStack.isEmpty()) return;

        int currentIndex = ui->stackedWidget->currentIndex();
        m_backStack.push(currentIndex);

        int nextPage = m_forwardStack.pop();
        ui->stackedWidget->setCurrentIndex(nextPage);
        updateNavButtionsState();
    });

    topLayout->addWidget(m_btnNavBack);
    topLayout->addWidget(m_btnNavForward);

    //搜索框
    topLayout->addSpacing(20);
    topLayout->addWidget(ui->lineEditSearch);
    topLayout->addWidget(ui->btnSearch);

    //登录部分细节
    topLayout->addStretch();
    //创建动态容器
    m_userInfoWidget = new QWidget(topBarWidget);
    QHBoxLayout *userLayout = new QHBoxLayout(m_userInfoWidget);
    userLayout->setContentsMargins(0,0,15,0);
    userLayout->setSpacing(8);
    //头像标签,默认隐藏
    m_labelAvatar=new QLabel(m_userInfoWidget);
    m_labelAvatar->setFixedSize(30,30);
    m_labelAvatar->setStyleSheet("background-color: transparent;");
    m_labelAvatar->hide();
    //登陆按钮
    m_btnLogin = new QPushButton("未登录",topBarWidget);
    m_btnLogin->setCursor(Qt::PointingHandCursor);
    m_btnLogin->setStyleSheet(
        "QPushButton {"
        "   color: #fbd9d9; "
        "   background: transparent; "
        "   font-size: 14px; "
        "   border: none;"
        "}"
        "QPushButton:hover { color: #ffffff; }"
    );
    userLayout->addWidget(m_labelAvatar);
    userLayout->addWidget(m_btnLogin);
    topLayout->addWidget(m_userInfoWidget);

    //三大按键
    QPushButton *btnMin = new QPushButton("-",topBarWidget);
    QPushButton *btnMax = new QPushButton("□", topBarWidget);
    QPushButton *btnClose = new QPushButton("✕", topBarWidget);

    btnMin->setFixedSize(45,60);
    btnMax->setFixedSize(45,60);
    btnClose->setFixedSize(45,60);

    QString ctrlStyle = "QPushButton { background: transparent; color: white; border: none; font-size: 14px; }"
                        "QPushButton:hover { background-color: rgba(255,255,255,0.2); }";
    QString closeStyle = "QPushButton { background: transparent; color: white; border: none; font-size: 16px; }"
                         "QPushButton:hover { background-color: #FF4C4C; }";

    btnMin->setStyleSheet(ctrlStyle);
    btnMax->setStyleSheet(ctrlStyle);
    btnClose->setStyleSheet(closeStyle);

    topLayout->addWidget(btnMin);
    topLayout->addWidget(btnMax);
    topLayout->addWidget(btnClose);

    //导航栏最顶端
    this->setMenuWidget(topBarWidget);

    //三大按键功能
    connect(btnMin,&QPushButton::clicked,this,&MainWindow::showMinimized);
    connect(btnClose,&QPushButton::clicked,this,&MainWindow::close );
    connect(btnMax,&QPushButton::clicked,this,[=](){
        if(this->isMaximized()){
            this->showNormal();
            btnMax->setText("□");
        }else{
            this->showMaximized();
            btnMax->setText("❐");
        }
    });
    //====================主界面宏观布局================
    QWidget *central = ui->centralwidget;
    //主干部分，上面内容，下面播放条
    QVBoxLayout *mainVLayout = new QVBoxLayout(central);
    mainVLayout->setContentsMargins(0,0,0,0);
    mainVLayout->setSpacing(0);
    //腰部，左边导航，右边窗口
    QHBoxLayout *midHLayout = new QHBoxLayout();
    midHLayout->setContentsMargins(0,0,0,0);
    midHLayout->setSpacing(0);
    // //左侧导航
    // ui->listNavigation->setFixedWidth(200);
    // ui->listNavigation->setFrameShape(QFrame::NoFrame);
    // //右侧窗口占满剩余空间
    // ui->stackedWidget->setContentsMargins(0,0,0,0);
    // //左右部分拼装到腰部
    // midHLayout->addWidget(ui->listNavigation);
    // midHLayout->addWidget(ui->stackedWidget,1);

    //创建一个包含上下上部分的左侧大容器
    QWidget *leftWidget = new QWidget();
    leftWidget->setFixedWidth(200);
    QVBoxLayout *leftLayout = new QVBoxLayout(leftWidget);
    leftLayout->setContentsMargins(0,0,0,0);
    leftLayout->setSpacing(0);
    //上半部分，原来的讲台菜单
    ui->listNavigation->setFixedHeight(160);
    ui->listNavigation->setFrameShape(QFrame::NoFrame);
    //下半部分，折叠歌单
    m_treePlaylists = new QTreeWidget(leftWidget);
    m_treePlaylists->setFrameShape(QFrame::NoFrame);
    m_treePlaylists->setHeaderHidden(true);//隐藏表头
    m_treePlaylists->setIndentation(15);//设置折叠缩进
    m_treePlaylists->setFocusPolicy(Qt::NoFocus);
    m_treePlaylists->setStyleSheet("background-color: transparent; QTreeWidget::item { height: 35px; }");
    //塞进布局
    leftLayout->addWidget(ui->listNavigation);
    leftLayout->addWidget(m_treePlaylists);
    //拼装到腰部
    midHLayout->addWidget(leftWidget);
    midHLayout->addWidget(ui->stackedWidget,1);


    //底部播放条
    ui->widgetBottom->setFixedHeight(75);
    //去掉原本布局
    if(ui->widgetBottom->layout()){
        delete ui->widgetBottom->layout();
    }
    //整体的水平布局
    QHBoxLayout *bottomLayout = new QHBoxLayout(ui->widgetBottom);
    bottomLayout->setContentsMargins(20,10,10,10);
    bottomLayout->setSpacing(20);
    //左侧信息区域(封面+垂直排列的歌名/歌手+收藏)
    ui->labelMiniCover->setFixedSize(50,50);
    ui->labelMiniCover->setScaledContents(true);
    ui->labelMiniCover->setStyleSheet("background-color: #111; border-radius: 4px;");

    QVBoxLayout *infoLayout = new QVBoxLayout();
    infoLayout->setAlignment(Qt::AlignVCenter);
    infoLayout->setSpacing(4);//歌手与歌名之间的间距

    QHBoxLayout *nameLayout = new QHBoxLayout();
    nameLayout->setSpacing(10);
    nameLayout->addWidget(ui->labelBottomName);
    nameLayout->addWidget(ui->btnFavourite);
    nameLayout->addStretch();

    infoLayout->addLayout(nameLayout);
    infoLayout->addWidget(ui->labelBottomArtist);

    //中央控制区
    QVBoxLayout *centerLayout = new QVBoxLayout();
    centerLayout->setAlignment(Qt::AlignVCenter);
    centerLayout->setSpacing(8);

    QHBoxLayout *controlsLayout = new QHBoxLayout();
    controlsLayout->setAlignment(Qt::AlignCenter);
    controlsLayout->setSpacing(30);
    controlsLayout->addWidget(ui->btnPlayMode);
    controlsLayout->addWidget(ui->btnPrevious);
    controlsLayout->addWidget(ui->btnPlayPause);
    controlsLayout->addWidget(ui->btnNext);

    QHBoxLayout *progressLayout = new QHBoxLayout();
    progressLayout->setAlignment(Qt::AlignCenter);
    progressLayout->addWidget(ui->labelTime);
    progressLayout->addWidget(ui->sliderProgress);

    centerLayout->addLayout(controlsLayout);
    centerLayout->addLayout(progressLayout);

    //右侧控制区
    QHBoxLayout *rightLayout = new QHBoxLayout();
    rightLayout->setAlignment(Qt::AlignVCenter | Qt::AlignRight);
    rightLayout->addWidget(ui->btnVolume);
    //组装底部布局控件
    bottomLayout->addWidget(ui->labelMiniCover);
    bottomLayout->addLayout(infoLayout);
    bottomLayout->addStretch(1);//左侧弹簧
    bottomLayout->addLayout(centerLayout,3);
    bottomLayout->addStretch(1);
    bottomLayout->addLayout(rightLayout);
    //腰部和底部塞进主干
    mainVLayout->addLayout(midHLayout,1);
    mainVLayout->addWidget(ui->widgetBottom);
    //配置搜索表格
    ui->tableSongs->setColumnCount(4);
    ui->tableSongs->setHorizontalHeaderLabels({"操作","标题","歌手","专辑"});
    //宽度与拉伸策略
    ui->tableSongs->setColumnWidth(0,45);//固定45像素宽度
    ui->tableSongs->horizontalHeader()->setSectionResizeMode(0,QHeaderView::Fixed);
    ui->tableSongs->horizontalHeader()->setSectionResizeMode(1,QHeaderView::Stretch);
    ui->tableSongs->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    ui->tableSongs->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    //美化属性
    ui->tableSongs->verticalHeader()->setDefaultSectionSize(40);//行高40
    ui->tableSongs->setSelectionBehavior(QAbstractItemView::SelectRows);//只能整行选中
    ui->tableSongs->setEditTriggers(QAbstractItemView::NoEditTriggers);//禁止修改文字
    ui->tableSongs->verticalHeader()->setVisible(false);//隐藏行号
    ui->tableSongs->setShowGrid(false);//取消网格线
    ui->tableSongs->setFocusPolicy(Qt::NoFocus);//取消选中时的虚线框

    //配置收藏表格
    ui->tableFavorites->setColumnCount(4);
    ui->tableFavorites->setHorizontalHeaderLabels({"操作","标题","歌手","专辑"});
    //宽度与拉伸策略
    ui->tableFavorites->setColumnWidth(0,45);//固定45像素宽度
    ui->tableFavorites->horizontalHeader()->setSectionResizeMode(0,QHeaderView::Fixed);
    ui->tableFavorites->horizontalHeader()->setSectionResizeMode(1,QHeaderView::Stretch);
    ui->tableFavorites->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    ui->tableFavorites->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);

    ui->tableFavorites->verticalHeader()->setDefaultSectionSize(40);//行高60
    ui->tableFavorites->setSelectionBehavior(QAbstractItemView::SelectRows);//只能整行选中
    ui->tableFavorites->setEditTriggers(QAbstractItemView::NoEditTriggers);//禁止修改文字
    ui->tableFavorites->verticalHeader()->setVisible(false);//隐藏行号
    ui->tableFavorites->setShowGrid(false);//取消网格线
    ui->tableFavorites->setFocusPolicy(Qt::NoFocus);//取消选中时的虚线框

    ui->tableSongs->verticalHeader()->setVisible(false);//隐藏表格左侧自带行号
    ui->tableSongs->setShowGrid(false);//取消表格的网格线
    ui->tableSongs->setFocusPolicy(Qt::NoFocus);//选中整行时，颜色贯穿第一列到最后一列

    ui->labelBottomName->setCursor(Qt::PointingHandCursor);
    ui->labelBottomArtist->setCursor(Qt::PointingHandCursor);
    ui->labelMiniCover->setCursor(Qt::PointingHandCursor);

    //音量悬浮控制器
    VolumeController *volCtrl = new VolumeController(ui->btnVolume, this, this);

    connect(volCtrl, &VolumeController::volumeChanged, this, [=](float vol){
        AudioPlayerManager::instance()->setVolume(vol); // 将音量传给全局播放引擎
    });

    //发现音乐-页面布局初始化
    QWidget *scrollContent = ui->scrollArea->widget();//获取滚动区的核心画板
    ui->scrollArea->setWidgetResizable(true);//允许根据窗口自动缩放
    ui->scrollArea->setFrameShape(QFrame::NoFrame);//去掉凹陷内框
    //给画板加垂直布局
    QVBoxLayout *scrollLayout = new QVBoxLayout(scrollContent);
    scrollLayout->setAlignment(Qt::AlignTop);//顶端对齐
    scrollLayout->setContentsMargins(20,20,20,20);//边缘留白

    //轮播图
    m_bannerWidget = new BannerWidget(scrollContent);
    scrollLayout->addWidget(m_bannerWidget);//加最上面

    //标题：推荐歌单
    QLabel *titleLabel = new QLabel("推荐歌单 >",scrollContent  );
    titleLabel->setStyleSheet("font-size:20px;font-weight:bold;margin-top:20px;margin-bottom:10px  ");
    titleLabel->setCursor(Qt::PointingHandCursor);
    scrollLayout->addWidget(titleLabel);
    //歌单网格容器
    QWidget *gridWidget = new QWidget(scrollContent);
    m_playlistGridLayout = new QGridLayout(gridWidget);
    m_playlistGridLayout ->setSpacing(15);//设置卡片之间的间距
    scrollLayout->addWidget(gridWidget);

    //歌单详情页
    m_detailPage = new PlaylistDetailPage(this);
    ui->stackedWidget->addWidget(m_detailPage);

    //歌曲详情页
    m_lyricDetailPage = new LyricDetailPage(this);
    ui->stackedWidget->addWidget(m_lyricDetailPage);

    // 获取歌单详情页里真实的那个表格
    QTableWidget *detailTable = m_detailPage->getSongTable();

    // 必须开启自定义菜单策略
    detailTable->setContextMenuPolicy(Qt::CustomContextMenu);

    // 绑定右键呼出菜单事件
    connect(detailTable, &QTableWidget::customContextMenuRequested, this, [=](const QPoint &pos){
        QTableWidgetItem *item = detailTable->itemAt(pos);
        if(!item) return;
        int row = item->row();

        if(row >= m_currentPlaylistSongs.size()) return;
        long long songId = m_currentPlaylistSongs[row].id;
        QString songName = m_currentPlaylistSongs[row].name;

        // 手捏暗黑菜单
        QMenu contextMenu(this);
        contextMenu.setStyleSheet(
            "QMenu { background-color: #252525; border: 1px solid #333; padding: 5px; border-radius: 6px; }"
            "QMenu::item { color: #ccc; padding: 6px 25px; font-size: 13px; }"
            "QMenu::item:selected { background-color: #FF4A4A; color: #fff; border-radius: 4px; }"
            "QMenu::separator { height: 1px; background: #333; margin: 5px 0; }"
            );

        QAction *actPlay = contextMenu.addAction("▶️ 立即播放");
        contextMenu.addSeparator();

        QMenu *subMenuAdd = contextMenu.addMenu("➕ 添加到歌单");
        for(const QJsonObject &plObj : m_createdPlaylists) {
            QString plName = plObj["name"].toString();
            long long plId = plObj["id"].toVariant().toLongLong();
            QAction *actPl = subMenuAdd->addAction("🎵 " + plName);

            connect(actPl, &QAction::triggered, this, [=](){
                qDebug() << "🛸 正在将歌曲" << songName << "添加至歌单 ID:" << plId;
                CloudMusicApi::instance()->addOrRemoveTrack("add", plId, songId);
            });
        }

        // 弹出菜单
        QAction *selectedAction = contextMenu.exec(detailTable->viewport()->mapToGlobal(pos));
        if(selectedAction == actPlay) {
            emit detailTable->cellDoubleClicked(row, 0); // 触发双击播放
        }
    });

    // 搜索页 & 翻页控制条
    QWidget *searchPage = ui->stackedWidget->widget(0); // 假设索引 0 是搜索页
    // 如果设计师里没加布局，我们强行给它加一个垂直布局
    if(!searchPage->layout()) {
        QVBoxLayout *searchLayout = new QVBoxLayout(searchPage);
        searchLayout->setContentsMargins(20, 0, 20, 20); // 边缘留白

        // 1. 把孤立的表格塞进布局，它就会瞬间充满整个页面！
        searchLayout->addWidget(ui->tableSongs);

        // 2. 创建底部翻页栏
        QWidget *pageWidget = new QWidget(searchPage);
        QHBoxLayout *pageLayout = new QHBoxLayout(pageWidget);
        pageLayout->setContentsMargins(0, 10, 0, 0);

        m_btnPrevPage = new QPushButton("< 上一页", pageWidget);
        m_btnNextPage = new QPushButton("下一页 >", pageWidget);
        m_lblPageInfo = new QLabel("第 1 页", pageWidget);

        // 翻页栏 QSS 美化
        QString pageBtnStyle = "QPushButton { background-color: #333; color: #ccc; border-radius: 4px; padding: 6px 15px; font-size: 13px; }"
                               "QPushButton:hover { background-color: #FF4A4A; color: #fff; }"
                               "QPushButton:disabled { background-color: transparent; color: #555; border: 1px solid #333; }";
        m_btnPrevPage->setStyleSheet(pageBtnStyle);
        m_btnNextPage->setStyleSheet(pageBtnStyle);
        m_lblPageInfo->setStyleSheet("color: #888; font-size: 13px; padding: 0 15px;");

        // 居中排版
        pageLayout->addStretch();
        pageLayout->addWidget(m_btnPrevPage);
        pageLayout->addWidget(m_lblPageInfo);
        pageLayout->addWidget(m_btnNextPage);
        pageLayout->addStretch();

        searchLayout->addWidget(pageWidget);
    }

}


void MainWindow::initConnections()
{
    connect(ui->btnSearch, &QPushButton::clicked, this, [=](){
        QString keyword = ui->lineEditSearch->text().trimmed();
        if(keyword.isEmpty()) return;

        m_currentSearchKeyword = keyword; // 记住关键词
        m_currentSearchPage = 1;          // 重置为第一页

        CloudMusicApi::instance()->searchSong(m_currentSearchKeyword, m_currentSearchPage);
    });

    //点击上一页
    connect(m_btnPrevPage, &QPushButton::clicked, this, [=](){
        if(m_currentSearchPage > 1) {
            m_currentSearchPage--;
            CloudMusicApi::instance()->searchSong(m_currentSearchKeyword, m_currentSearchPage);
        }
    });

    //点击下一页
    connect(m_btnNextPage, &QPushButton::clicked, this, [=](){
        // 判断是否还没到最后一页 (每页 30 首)
        if (m_currentSearchPage * 30 < m_totalSearchCount) {
            m_currentSearchPage++;
            CloudMusicApi::instance()->searchSong(m_currentSearchKeyword, m_currentSearchPage);
        }
    });

    // 接收满血版结果并渲染 (直接替换旧的 searchFinished 监听)
    connect(CloudMusicApi::instance(), &CloudMusicApi::searchFinished, this, [=](QList<CloudSong> list, int totalCount, int currentPage){
        m_currentSearchList = list;
        m_totalSearchCount = totalCount;
        m_currentSearchPage = currentPage;

        PlaylistManager::instance()->setPlaylist(list);
        renderTable(ui->tableSongs, list);
        navigateTo(0);

        // 动态计算总页数，并控制按钮变灰或高亮
        int totalPages = (totalCount + 29) / 30; // 向上取整计算页数
        m_lblPageInfo->setText(QString("第 %1 页 / 共 %2 页").arg(currentPage).arg(totalPages));

        m_btnPrevPage->setEnabled(currentPage > 1);
        m_btnNextPage->setEnabled(currentPage < totalPages);
    });
    //异步接收封面，并渲染出来
    connect(ImageManager::instance(), &ImageManager::coverLoaded, this, [=](int row, const QPixmap &pixmap){
        // 安全检查：防止搜索得太快，旧图片返回时行数已经对不上了
        if (row >= ui->tableSongs->rowCount()) return;

        QTableWidgetItem *coverItem = new QTableWidgetItem();
        coverItem->setData(Qt::DecorationRole, pixmap);
        ui->tableSongs->setItem(row, 0, coverItem);
    });
    //进度条总时长的信号槽
    connect(AudioPlayerManager::instance(), &AudioPlayerManager::durationChanged, this, [=](qint64 duration){
        ui->sliderProgress->setMaximum(duration);
    });
    //时间标签变化的信号槽
    connect(AudioPlayerManager::instance(), &AudioPlayerManager::positionChanged, this, [=](qint64 position){
        //更新进度条和时间文字
        ui->sliderProgress->setValue(position);
        qint64 duration = AudioPlayerManager::instance()->getDuration();
        ui->labelTime->setText(formatTime(position)+ "/"+formatTime(duration));
    });
    //进度条变化的信号槽
    connect(ui->sliderProgress, &QSlider::sliderMoved, this, [=](int position){
        AudioPlayerManager::instance()->setPosition(position);
    });
    //按钮文本变化的信号槽
    connect(ui->btnPlayPause, &QPushButton::clicked, this, [=](){
        AudioPlayerManager::instance()->togglePlayPause();
    });
    connect(AudioPlayerManager::instance(), &AudioPlayerManager::stateChanged, this, [=](bool isPlaying){
        if(isPlaying){
            ui->btnPlayPause->setText(tr("暂停"));
        } else {
            ui->btnPlayPause->setText(tr("播放"));
        }
    });

    //自动连播,时刻关注播放器的状态
    connect(AudioPlayerManager::instance(), &AudioPlayerManager::needNextTrack, PlaylistManager::instance(), [=](){
        PlaylistManager::instance()->next(true);
    });

    //下一首
    connect(ui->btnNext, &QPushButton::clicked, PlaylistManager::instance(), [=](){
        PlaylistManager::instance()->next(false);
    });

    //上一首
    connect(ui->btnPrevious, &QPushButton::clicked, PlaylistManager::instance(), &PlaylistManager::prev);
    //播放模式切换
    connect(ui->btnPlayMode,&QPushButton::clicked,PlaylistManager::instance(),&PlaylistManager::toggleMode);

    connect(PlaylistManager::instance(), &PlaylistManager::modeChanged, this,[=](PlaylistManager::PlayMode mode){
        if(mode == PlaylistManager::SingleLoop) ui->btnPlayMode->setText(tr("单曲循环"));
        else if(mode == PlaylistManager::RandomPlay) ui->btnPlayMode->setText(tr("随机播放"));
        else ui->btnPlayMode->setText(tr("列表循环"));
    });

    connect(ui->lineEditSearch, &QLineEdit::returnPressed, ui->btnSearch, &QPushButton::click);
    //将输入框的回车信号，关联在搜索按钮的点击上面

    //点击封面图跳转歌曲详情页
    connect(ui->labelMiniCover, &ClickableLabel::clicked, this, [=](){
        navigateToWidget(m_lyricDetailPage);
    });
    //点击歌曲名跳转歌曲详情页
    connect(ui->labelBottomName, &ClickableLabel::clicked, this, [=](){
        navigateToWidget(m_lyricDetailPage);
    });
    //点击收起，返回
    connect(ui->btnCollapse, &QPushButton::clicked, this, [=](){
        navigateTo(0);
    });
    connect(ui->btnArtishBack, &QPushButton::clicked, this, [=](){
        navigateTo(0);
    });

    //点击歌手名字，进入歌手详情页
    connect(ui->labelBottomArtist, &ClickableLabel::clicked, this, [=](){
        const CloudSong* currentSong = PlaylistManager::instance()->getCurrentSong();
        if(!currentSong || currentSong->artist.isEmpty() || currentSong->artist=="歌手")
        {
            return;
        }
        navigateTo(2);
        showArtistDetail(currentSong->artistId,currentSong->artist);
    });

    //树状图双击切歌
    connect(ui->treeArtistSongs,&QTreeWidget::itemDoubleClicked, this, [=](QTreeWidgetItem *item,int column){
        if(item->parent() == nullptr) return;

        int originalRow = item->data(0,Qt::UserRole).toInt();
        PlaylistManager::instance()->playIndex(originalRow);
    });
    //歌词系统解耦
    // 1. 底层时间变化 -> 直接喂给控制器计算
    connect(AudioPlayerManager::instance(), &AudioPlayerManager::positionChanged, LyricController::instance(), &LyricController::updatePosition);

    // 2. 网络拿到原始文本 -> 直接喂给控制器解析
    connect(CloudMusicApi::instance(), &CloudMusicApi::lyricFetched, LyricController::instance(), &LyricController::loadLyric);

    //更新UI
    connect(PlaylistManager::instance(), &PlaylistManager::trackChanged,this,[=](int row,const CloudSong &song){
        //动态判断高亮位置
        QWidget *currentPage = ui->stackedWidget->currentWidget();
        if(currentPage == m_detailPage){
            m_detailPage->getSongTable()->selectRow(row);
        }else if(ui->stackedWidget->currentIndex()==0){
            ui->tableSongs->selectRow(row);
        }else if(ui->stackedWidget->currentIndex() == 3){
            ui->tableFavorites->selectRow(row);
        }

        //更新标签文字
        ui->labelBottomName->setText(song.name);
        ui->labelBottomArtist->setText(song.artist);
        //更新状态
        bool isFav = m_likeSongIds.contains(song.id);
        ui->btnFavourite->setText(isFav ? "❤️" : "🤍");

        //校验图片
        QUrl url(song.coverUrl);
        if(!url.isValid() || song.coverUrl.isEmpty())
        {
            ui->labelMiniCover->setPixmap(QPixmap("://default_cover.png"));
            return;
        }
        //临时网络管理器，下载封面，用完即焚
        QNetworkAccessManager *tempNam = new QNetworkAccessManager(this);
        QNetworkReply *reply=tempNam->get(QNetworkRequest(url));

        connect(reply,&QNetworkReply::finished,this,[=](){
            if(reply->error() == QNetworkReply::NoError){
                QByteArray data = reply->readAll();
                QPixmap pix;
                if(pix.loadFromData(data))
                {
                    ui->labelMiniCover->setPixmap(pix.scaled(40,40,Qt::KeepAspectRatio,Qt::SmoothTransformation));
                    ui->labelFullCover->setPixmap(pix);
                    ui->labelFullCover->setScaledContents(true);
                }
            }
            reply->deleteLater();
            tempNam->deleteLater();
        });

        CloudMusicApi::instance()->getLyric(song.id);
        CloudMusicApi::instance()->getSongUrl(song.id);
    });

    // 🌟 接收云端返回的真实 VIP 歌曲 URL，强行喂给播放器
    connect(CloudMusicApi::instance(), &CloudMusicApi::songUrlFetched, this, [=](const QString &realAudioUrl){
        qDebug() << "🚀 正在向播放引擎注入尊贵的云端真实 URL:" << realAudioUrl;
        AudioPlayerManager::instance()->playSong(realAudioUrl);

        // 强行开始播放
        //AudioPlayerManager::instance()->play();
    });

    //收藏
    connect(ui->btnFavourite, &QPushButton::clicked, this, [=](){
        const CloudSong* currentSong = PlaylistManager::instance()->getCurrentSong();
        if(!currentSong) return;
        //查询云端
        bool isFav = m_likeSongIds.contains(currentSong->id);
        ui->btnFavourite->setText(!isFav ? "❤️" : "🤍");

        if(!isFav) m_likeSongIds.insert(currentSong->id);
        else m_likeSongIds.remove(currentSong->id);
        //发送网络请求
        CloudMusicApi::instance()->likeSong(currentSong->id,!isFav);
    });
    //同步图标
    connect(CloudMusicApi::instance(), &CloudMusicApi::songLikeStatus, this, [=](long long songId,bool like){
        //更新全局爱心
        if(like){
            m_likeSongIds.insert(songId);
        }else{
            m_likeSongIds.remove(songId);
        }
        //如果云端刚操作的歌曲，是底部正在播放的歌曲，立刻刷新状态
        const CloudSong* currentSong = PlaylistManager::instance()->getCurrentSong();
        if(currentSong && currentSong->id == songId){
            ui->btnFavourite->setText(like ? "❤️" : "🤍");
        }
        //自动化扫描，让搜索结果列表里的这首歌红心同步变色
        for(int r=0;r<ui->tableSongs->rowCount();++r){
            int idx = ui->tableSongs->item(r,0)->data(Qt::UserRole).toInt();
            if(idx >= 0 && idx<m_currentSearchList.size() && m_currentSearchList[idx].id==songId){
                ui->tableSongs->item(r, 0)->setText(like ? "♥" : "♡");
                ui->tableSongs->item(r, 0)->setForeground(QBrush(like ? Qt::red : Qt::gray));
            }
        }
        //自动化扫描，让歌单详情页的这首歌红心同步变色
        QTableWidget *detailTable = m_detailPage->getSongTable();
        for(int r = 0; r < detailTable->rowCount(); ++r) {
            int idx = detailTable->item(r, 0)->data(Qt::UserRole).toInt();
            if(idx >= 0 && idx < m_currentPlaylistSongs.size() && m_currentPlaylistSongs[idx].id == songId) {
                detailTable->item(r, 0)->setText(like ? "♥" : "♡");
                detailTable->item(r, 0)->setForeground(QBrush(like ? Qt::red : Qt::gray));
            }
        }
    });

    //监听导航栏
    connect(ui->listNavigation,&QListWidget::itemClicked,this,[=](QListWidgetItem *item){
        QString menuName = item->text();
        if(menuName == "发现音乐"){
            navigateTo(4);

            CloudMusicApi::instance()->getBanners();
            CloudMusicApi::instance()->getPersonalizedPlaylists(10);
        }
        else if(menuName == "我喜欢的音乐"){
            //如果拿到云端ID
            if(m_cloudLikedPlaylistId > 0){
                navigateToWidget(m_detailPage);
                //清空旧数据
                m_detailPage->getSongTable()->clearContents();
                m_detailPage->getSongTable()->setRowCount(0);
                //呼叫api拉取专属歌单的所有歌曲和详情
                CloudMusicApi::instance()->getPlaylistSongs(m_cloudLikedPlaylistId);
                CloudMusicApi::instance()->getPlaylistDetail(m_cloudLikedPlaylistId);
            }else{//本地数据
                //定位到喜欢页
                navigateTo(3);
                //从数据库中获取喜欢的音乐
                m_faovriteList = DatabaseManager::instance()->getAllFavourite();
                //把内容显示出来v
                renderTable(ui->tableFavorites, m_faovriteList);
            }
        }
    });
    //双击播放我喜欢的音乐这一页的歌曲
    connect(ui->tableFavorites, &QTableWidget::cellDoubleClicked,this,[=](int row,int col){
        //获取数据
        QList<CloudSong> favList = DatabaseManager::instance()->getAllFavourite();
        //将播放管家的底层列表替换为当前列表
        PlaylistManager::instance()->setPlaylist(favList);
        //播放
        PlaylistManager::instance()->playIndex(row);
    });
    //双击播放
    connect(ui->treeArtistSongs, &QTreeWidget::itemDoubleClicked,this,[=](QTreeWidgetItem *item, int column){
        if(item->parent()==nullptr) return;//父节点，则返回
        int originalRow = item->data(0,Qt::UserRole).toInt();

        PlaylistManager::instance()->setPlaylist(m_currentArtistList);
        PlaylistManager::instance()->playIndex(originalRow);
    });
    //收到歌手的专辑列表
    connect(CloudMusicApi::instance(),&CloudMusicApi::artistAlbumsFetched, this,[=](const QList<CloudAlbum> &albums){
        ui->treeArtistSongs->clear();

        for(const CloudAlbum &album:albums)
        {
            QTreeWidgetItem *albumItem = new QTreeWidgetItem(ui->treeArtistSongs);
            albumItem->setText(0,"专辑+"+album.name);
            albumItem->setData(0,Qt::UserRole, album.id);
            albumItem->setData(0,Qt::UserRole+1,false);

            QFont font = albumItem->font(0);
            font.setBold(true);
            albumItem->setFont(0,font);

            QTreeWidgetItem *placeholder = new QTreeWidgetItem(albumItem);
            placeholder->setText(0,"正在加载专辑歌曲....");
        }
    });

    //展开专辑
    connect(ui->treeArtistSongs, &QTreeWidget::itemExpanded, this, [=](QTreeWidgetItem *item){
        if(item->parent() != nullptr) return;
        bool hasLoaded = item->data(0,Qt::UserRole+1).toBool();
        if(hasLoaded) return;
        int albumId = item->data(0,Qt::UserRole).toInt();
        CloudMusicApi::instance()->getAlbumSongs(albumId);
    });

    //填充歌曲到树形图中
    connect(CloudMusicApi::instance(), &CloudMusicApi::albumSongsFetched, this, [=](int albumId, const QList<CloudSong> &songs){
        //搜索哪张专辑在请求数据
        for(int i=0;i<ui->treeArtistSongs->topLevelItemCount();++i)
        {
            QTreeWidgetItem *albumItem=ui->treeArtistSongs->topLevelItemCount()>0 ?ui->treeArtistSongs->topLevelItem(i):nullptr;
            if(!albumItem) continue;
            if(albumItem->data(0,Qt::UserRole).toInt() == albumId)
            {
                //找到了，先清空“正在加载”的占位
                qDeleteAll(albumItem->takeChildren());
                //填入真实歌曲
                for(const CloudSong &song : songs)
                {
                    QTreeWidgetItem *songItem = new QTreeWidgetItem(albumItem);
                    songItem->setText(0,"歌曲："+song.name+"-"+song.artist);

                    //将这首歌在全局试图暂存区m_currentArtistList里的未来位置存下来
                    m_currentArtistList.append(song);
                    int visualIndex = m_currentArtistList.size()-1;
                    songItem->setData(0,Qt::UserRole+1,true);
                }
                //打上标记，这张专辑已经加载完毕了，下次不需重新查询
                albumItem->setData(0,Qt::UserRole+1,true);
            }
        }
    });

    //监听搜索表格的收藏单击
    connect(ui->tableSongs,&QTableWidget::cellClicked,this, [=](int row,int col){
        if(col!=0) return;//如果点击的不是第0列的红心，则返回
        //取出索引
        int index = ui->tableSongs->item(row,0)->data(Qt::UserRole).toInt();
        if(index<0 || index >= m_currentSearchList.size()) return;
        CloudSong song = m_currentSearchList[index];

        //如果在库内就删掉，不在就加入
        if(DatabaseManager::instance()->isFavourite(song.id))
        {
            DatabaseManager::instance()->removeFavourite(song.id);
        }else{
            DatabaseManager::instance()->addFavourite(song);
        }
        //重新检查状态，刷新红心的状态
        bool isFav = m_likeSongIds.contains(song.id);
        CloudMusicApi::instance()->likeSong(song.id,!isFav);
    });
    //监听收藏表格的收藏单击
    connect(ui->tableFavorites,&QTableWidget::cellClicked,this,[=](int row,int col){
        if(col != 0)return;
        int index = ui->tableFavorites->item(row,0)->data(Qt::UserRole).toInt();
        if(index<0 || index >= m_faovriteList.size()) return;
        CloudSong song = m_faovriteList[index];
        //在收藏里点击红心，必定是取消
        DatabaseManager::instance()->removeFavourite(song.id);
        //因为数据变了，重新拉去数据库并刷新表格
        m_faovriteList=DatabaseManager::instance()->getAllFavourite();
        renderTable(ui->tableFavorites, m_faovriteList);
    });

    connect(CloudMusicApi::instance(), &CloudMusicApi::bannersFetched, this, [=](const QList<CloudBanner> &banners){
        if(m_bannerWidget) {
            m_bannerWidget->setBanners(banners);
        }
    });

    // 🌟 接收专属的每日推荐歌曲并渲染到歌单详情页
    connect(CloudMusicApi::instance(), &CloudMusicApi::dailyRecommendSongsFetched, this, [=](const QList<CloudSong> &songs){
        qDebug() << "📅 成功获取每日推荐歌曲，共" << songs.size() << "首";
        m_currentPlaylistSongs = songs; // 存入当前页面上下文，方便双击播放
        renderTable(m_detailPage->getSongTable(), songs);
        m_detailPage->updateTableHeight(songs.size());
    });

    // 每日歌曲和推荐歌单
    connect(CloudMusicApi::instance(), &CloudMusicApi::personalizedPlaylistFetched, this, [=](const QList<CloudPlaylist> &playlists){

        QLayoutItem *child;
        while ((child = m_playlistGridLayout->takeAt(0)) != nullptr) {
            delete child->widget();
            delete child;
        }
        //每日推荐
        PlaylistItemWidget *dailyWidget = new PlaylistItemWidget(this);
        CloudPlaylist dailyData;
        dailyData.id = -1;
        dailyData.name = "每日歌曲推荐";
        dailyData.playCount = 0;
        dailyData.picUrl = "http://p1.music.126.net/1dXV2iB8BqTzwmB2F_0kGw==/109951165241851219.jpg";

        dailyWidget->setPlaylistData(dailyData);
        m_playlistGridLayout->addWidget(dailyWidget, 0, 0);

        connect(dailyWidget, &PlaylistItemWidget::clicked, this, [=](){
            navigateToWidget(m_detailPage);
            m_detailPage->getSongTable()->clearContents();
            m_detailPage->getSongTable()->setRowCount(0);

            m_detailPage->setHeaderInfo("每日歌曲推荐", dailyData.picUrl, "你的专属雷达", "根据你的音乐口味生成，每天6:00更新", "");

            CloudMusicApi::instance()->getDailyRecommendSongs();
        });

        // 3将云端返回的真实歌单从 1 号位开始顺延排版
        for(int i = 0; i < playlists.size() && i < 9; ++i)
        {
            PlaylistItemWidget *itemWidget = new PlaylistItemWidget(this);
            itemWidget->setPlaylistData(playlists[i]);

            // 因为 0 号被日历占了，所以真实歌单的实际位置是 i + 1
            int pos = i + 1;
            int row = pos / 5; // 商
            int col = pos % 5; // 余数
            m_playlistGridLayout->addWidget(itemWidget, row, col);

            // 点击其他正常歌单，走普通的详情接口
            connect(itemWidget, &PlaylistItemWidget::clicked, this, [=](long long playlistId){
                navigateToWidget(m_detailPage);
                m_detailPage->getSongTable()->clearContents();
                m_detailPage->getSongTable()->setRowCount(0);
                CloudMusicApi::instance()->getPlaylistSongs(playlistId);
                CloudMusicApi::instance()->getPlaylistDetail(playlistId);
            });
        }
    });
    //歌单详情页的监听
    //歌曲列表数据
    connect(CloudMusicApi::instance(),&CloudMusicApi::playlistSongsFetched,this,[=](const QList<CloudSong> &songs){
        qDebug()<<"成功获取歌单，共"<<songs.size()<<"首";
        m_currentPlaylistSongs = songs;
        renderTable(m_detailPage->getSongTable(),songs);
        //根据歌曲数目调整滚动高度
        m_detailPage->updateTableHeight(songs.size());
    });
    //歌曲单元数据
    connect(CloudMusicApi::instance(),&CloudMusicApi::playlistDetailFetched,this,[=](const CloudPlaylistDetail &detail){
        m_detailPage->setHeaderInfo(detail.name, detail.coverImgUrl, detail.creatorName, detail.description, detail.tags);
    });
    //播放全部按钮
    connect(m_detailPage,&PlaylistDetailPage::playAllClicked,this,[=](){
        if(m_currentPlaylistSongs.isEmpty()) return;
        PlaylistManager::instance()->setPlaylist(m_currentPlaylistSongs);
        PlaylistManager::instance()->playIndex(0);
    });
    //监听收藏红心 (详情页表格)
    connect(m_detailPage->getSongTable(), &QTableWidget::cellClicked, this, [=](int row, int col){
        if(col != 0) return;

        QTableWidget *table = m_detailPage->getSongTable();
        int index = table->item(row, 0)->data(Qt::UserRole).toInt();
        if(index < 0 || index >= m_currentPlaylistSongs.size()) return;
        CloudSong song = m_currentPlaylistSongs[index];

        bool isFav = m_likeSongIds.contains(song.id);

        // ==========================================
        // 🌟 终极绝杀：【乐观更新】点击瞬间强行变色，拒绝傻等！
        // ==========================================
        table->item(row, 0)->setText(!isFav ? "♥" : "♡");
        table->item(row, 0)->setForeground(QBrush(!isFav ? Qt::red : Qt::gray));

        // 瞬间同步本地数据库和内存基因库
        if(!isFav){
            DatabaseManager::instance()->addFavourite(song);
            m_likeSongIds.insert(song.id);
        } else {
            DatabaseManager::instance()->removeFavourite(song.id);
            m_likeSongIds.remove(song.id);
        }

        // 界面已经变完了，后台再去慢慢发网络请求同步给云端
        CloudMusicApi::instance()->likeSong(song.id, !isFav);
    });
    //双击播放
    connect(m_detailPage->getSongTable(), &QTableWidget::cellDoubleClicked, this, [=](int row, int col){
        PlaylistManager::instance()->setPlaylist(m_currentPlaylistSongs);
        PlaylistManager::instance()->playIndex(row);
    });
    //点击按钮弹出登录框
    connect(m_btnLogin,&QPushButton::clicked,this,[=]{
        if(m_btnLogin->text() == "未登录"){
            LoginDialog *loginDlg = new LoginDialog(this);
            connect(loginDlg,&LoginDialog::loginSuccess,this,[=](){
                //登录成功后，拉取用户信息
                CloudMusicApi::instance()->getLoginStatus();
                CloudMusicApi::instance()->getPersonalizedPlaylists(10);
            });
            loginDlg->exec();
            loginDlg->deleteLater();
        }else{
            QMenu *userMenu = new QMenu(this);
            userMenu->setObjectName("userMenu");
            userMenu->addAction("我的会员");
            userMenu->addAction("个人信息设置");
            userMenu->addSeparator();

            QAction *actionLogout = new QAction("退出登录",this);
            userMenu->addAction(actionLogout);

            connect(actionLogout,&QAction::triggered,this,[=](){
                CloudMusicApi::instance()->logout();
                m_labelAvatar->hide();
                m_btnLogin->setText("未登录");
                m_likeSongIds.clear();
                m_cloudLikedPlaylistId = 0;
            });
            userMenu->exec(m_btnLogin->mapToGlobal(QPoint(0,m_btnLogin->height()+5)));
            userMenu->deleteLater();
        }
    });
    //拿到用户信息之后，界面改变
    connect(CloudMusicApi::instance(),&CloudMusicApi::userInfoFetchecd,this,[=](const QString &avatarUrl, const QString &nickname, long long userId){
        //显示头像和昵称
        m_labelAvatar->show();
        m_btnLogin->setText(nickname);
        m_currentUserId = userId;
        //异步下载头像图片
        QNetworkAccessManager *tempNam = new QNetworkAccessManager(this);
        QNetworkReply *reply = tempNam->get(QNetworkRequest(QUrl(avatarUrl+"?param=100y100")));
        connect(reply, &QNetworkReply::finished,this,[=](){
            if(reply->error() == QNetworkReply::NoError){
                QByteArray data = reply->readAll();
                QPixmap rawPix;
                if(rawPix.loadFromData(data)){
                    QPixmap circularPix(30,30);
                    circularPix.fill(Qt::transparent);

                    QPainter painter(&circularPix);
                    painter.setRenderHint(QPainter::Antialiasing);
                    painter.setRenderHint(QPainter::SmoothPixmapTransform);

                    QPainterPath path;
                    path.addEllipse(0,0,30,30);
                    painter.setClipPath(path);
                    painter.drawPixmap(0,0,30,30,rawPix.scaled(30,30,Qt::KeepAspectRatioByExpanding,Qt::SmoothTransformation));
                    m_labelAvatar->setPixmap(circularPix);
                }
            }
            reply->deleteLater();
            tempNam->deleteLater();
            CloudMusicApi::instance()->getUserPlaylists(userId);
            CloudMusicApi::instance()->getLikelist(userId);
        });
    });
    //处理拉去回来的用户歌单列表
    connect(CloudMusicApi::instance(),&CloudMusicApi::userPlaylistsFetched,this,[=](const QList<QJsonObject> &playlists){
        if(playlists.isEmpty()) return ;
        //0号歌单是我喜欢的音乐
        m_cloudLikedPlaylistId = playlists[0]["id"].toVariant().toLongLong();
        //清空暂存区，把剩下的歌单装进“创建的歌单”列表里
        m_createdPlaylists.clear();
        m_collectedPlaylists.clear();
        //遍历歌单
        for(int i=1;i<playlists.size();++i){
            QJsonObject plObj=playlists[i];
            long long creatorId = plObj["creator"].toObject()["userId"].toVariant().toLongLong();
            if(creatorId == m_currentUserId){
                m_createdPlaylists.append(plObj);
            }else{
                m_collectedPlaylists.append(plObj);
            }
        }
        renderPlaylistsTree();
    });
    //收到云端红心列表
    connect(CloudMusicApi::instance(),&CloudMusicApi::likelistFetched,this,[=](const QList<long long> ids){
        m_likeSongIds.clear();
        for(long long id : ids){
            m_likeSongIds.insert(id);
        }
        qDebug() << "💖 成功同步云端红心歌曲，总计：" << m_likeSongIds.size() << "首！";

        // 🌟【时差拯救者】：数据一旦落地，立刻回头扫描屏幕上已经画好的表格，强行染红！
        // 1. 扫描并同步主页的搜索结果表格
        for(int r = 0; r < ui->tableSongs->rowCount(); ++r){
            int idx = ui->tableSongs->item(r, 0)->data(Qt::UserRole).toInt();
            if(idx >= 0 && idx < m_currentSearchList.size()){
                bool isFav = m_likeSongIds.contains(m_currentSearchList[idx].id);
                ui->tableSongs->item(r, 0)->setText(isFav ? "♥" : "♡");
                ui->tableSongs->item(r, 0)->setForeground(QBrush(isFav ? Qt::red : Qt::gray));
            }
        }

        // 2. 扫描并同步右侧歌单详情页的表格
        QTableWidget *detailTable = m_detailPage->getSongTable();
        for(int r = 0; r < detailTable->rowCount(); ++r) {
            int idx = detailTable->item(r, 0)->data(Qt::UserRole).toInt();
            if(idx >= 0 && idx < m_currentPlaylistSongs.size()) {
                bool isFav = m_likeSongIds.contains(m_currentPlaylistSongs[idx].id);
                detailTable->item(r, 0)->setText(isFav ? "♥" : "♡");
                detailTable->item(r, 0)->setForeground(QBrush(isFav ? Qt::red : Qt::gray));
            }
        }
    });
    //左侧折叠歌单的监听
    connect(m_treePlaylists,&QTreeWidget::itemClicked,this,[=](QTreeWidgetItem *item, int column){
        if(item->parent() == nullptr) return;//点击到了父节点，则忽略
        //取出节点里的Id
        long long playlistId = item->data(0,Qt::UserRole).toLongLong();
        qDebug()<<"侧边栏点击了歌单，准备跳转，歌单ID："<<playlistId;
        //用之前封装好的
        navigateToWidget(m_detailPage);
        //清空上一组旧数据
        m_detailPage->getSongTable()->clearContents();
        m_detailPage->getSongTable()->setRowCount(0);
        //拉取歌单信息
        CloudMusicApi::instance()->getPlaylistSongs(playlistId);
        CloudMusicApi::instance()->getPlaylistDetail(playlistId);
    });

    connect(m_lyricDetailPage,&LyricDetailPage::playlistClicked,this,[=](long long playlistId){
        qDebug() << "🛸 从沉浸式歌词页跨界点击了推荐歌单！目标ID:" << playlistId;

        // 1. 强行将右侧的主堆叠窗口切到歌单详情画板 m_detailPage
        navigateToWidget(m_detailPage);

        // 2. 刷新歌单详情页的 UI，将其洗刷干净
        m_detailPage->getSongTable()->clearContents();
        m_detailPage->getSongTable()->setRowCount(0);

        // 3. 呼叫大管家调集云端数据，重新填满详情页
        CloudMusicApi::instance()->getPlaylistSongs(playlistId);
        CloudMusicApi::instance()->getPlaylistDetail(playlistId);
    });

    //监听歌单创建成功的信号
    connect(CloudMusicApi::instance(), &CloudMusicApi::playlistCreated, this, [=](bool success){
        if(success) {
            qDebug() << "✨ 歌单创建大成功！等待云端数据库同步...";

            // 延迟 1.5 秒，完美避开网易云主从库同步延迟
            QTimer::singleShot(1500, this, [=](){

                // 🚨 核心修正：直接用咱们刚才存在内存里的 m_currentUserId！绝不读盘，绝不报错！
                if(m_currentUserId > 0) {
                    qDebug() << "🔄 延时结束！正在向云端重新拉取最新歌单，UID:" << m_currentUserId;
                    CloudMusicApi::instance()->getUserPlaylists(m_currentUserId);
                } else {
                    qDebug() << "❌ 刷新失败：内存中的 ID 竟然为 0！";
                }

            });

        } else {
            QMessageBox::warning(this, "提示", "创建歌单失败，请稍后重试");
        }
    });
    //监听歌单曲目操作完成的反馈
    connect(CloudMusicApi::instance(), &CloudMusicApi::trackOpFinished, this, [=](bool success, const QString &op, const QString &msg){
        if(success) {
            qDebug() << "🎉 歌单数据操作成功！操作类型：" << op;

            // 这里可以用你原有的状态栏显示，或者弹个小提示
            if(op == "add") {
                // 可以做一个酷炫的临时悬浮 Toast 提示“已成功加入歌单”
                qDebug() << "✨ 歌曲已成功同步至云端歌单！";
            } else if(op == "del") {
                qDebug() << "✨ 歌曲已成功从云端歌单中移除！";
                // 🚨 如果当前页面正是被删除的这个歌单详情页，还可以顺手重新拉取一下列表，实现无缝“消失”动画！
            }
        } else {
            QMessageBox::warning(this, "提示", "操作失败：" + msg);
        }
    });


}


QString MainWindow::formatTime(qint64 ms)
{
    int seconds = (ms/1000)%60;
    int minutes = (ms/60000)%60;
    return QString("%1:%2").arg(minutes, 2, 10, QChar('0')).arg(seconds,2,10,QChar('0'));
}

void MainWindow::playSong(int row)
{
    PlaylistManager::instance()->playIndex(row);

}

void MainWindow::showArtistDetail(long long artistId, const QString &artistName)
{
    //设置抬头文字
    ui->labelArtistTitle->setText( artistName + tr("的所有专辑"));
    //清空上一个节点
    ui->treeArtistSongs->clear();

    //清空暂存区，准备接收新数据
    m_currentArtistList.clear();
    //发起网络请求
    CloudMusicApi::instance()->getArtistAlbums(artistId);
}

void MainWindow::renderTable(QTableWidget *targetTable,const QList<CloudSong> &list)
{
    if(!targetTable) return;

    targetTable->clearContents();
    targetTable->setRowCount(list.size());

    for(int i=0;i<list.size();++i){
        const CloudSong &song = list[i];
        //查询是否收藏
        bool isFav = m_likeSongIds.contains(song.id);
        QTableWidgetItem *favItem = new QTableWidgetItem(isFav ? "♥" : "♡");
        favItem->setTextAlignment(Qt::AlignCenter);
        favItem->setForeground(QBrush(isFav ? Qt::red:Qt::gray));
        favItem->setData(Qt::UserRole,i);//把当前索引藏进去

        QTableWidgetItem *nameItem = new QTableWidgetItem(song.name);
        QTableWidgetItem *artistItem = new QTableWidgetItem(song.artist);
        QTableWidgetItem *albumItem = new QTableWidgetItem(song.album);

        targetTable->setItem(i,0,favItem);
        targetTable->setItem(i,1,nameItem);
        targetTable->setItem(i,2,artistItem);
        targetTable->setItem(i,3,albumItem);
    }
}

void MainWindow::mousePressEvent(QMouseEvent *event)
{
    if(event->button() == Qt::LeftButton && event->pos().y()<60){
        m_dragPosition = event->globalPosition().toPoint()-this->frameGeometry().topLeft();
        event->accept();
    }
}

void MainWindow::mouseMoveEvent(QMouseEvent *event)
{
    if((event->buttons()&Qt::LeftButton)&&!m_dragPosition.isNull()){
        this->move(event->globalPosition().toPoint()-m_dragPosition);
        event->accept();
    }
}
//索引跳转
void MainWindow::navigateTo(int pageIndex)
{
    int currentIndex = ui->stackedWidget->currentIndex();
    if(currentIndex == pageIndex) return;//已在当前页，则不跳转

    m_backStack.push(currentIndex);//跳转前，把当前页压入后退栈
    m_forwardStack.clear(); //发生了新的主动跳转，旧的前进历史直接作废

    ui->stackedWidget->setCurrentIndex(pageIndex);
    updateNavButtionsState();
}
//针对自定义组件的重载接口
void MainWindow::navigateToWidget(QWidget *widget)
{
    int index = ui->stackedWidget->indexOf(widget);
    if(index != -1){
        navigateTo(index);
    }
}
//动态刷新按钮状态
void MainWindow::updateNavButtionsState()
{
    m_btnNavBack->setEnabled(!m_backStack.isEmpty());
    m_btnNavForward->setEnabled(!m_forwardStack.isEmpty());

    QString disabledStyle = "background-color: rgba(0,0,0,0.05); color: rgba(255,255,255,0.3);";
    QString enabledStyle = "background-color: rgba(0,0,0,0.1); color: white;";
    m_btnNavBack->setStyleSheet(m_backStack.isEmpty()?disabledStyle:enabledStyle);
    m_btnNavForward->setStyleSheet(m_forwardStack.isEmpty()?disabledStyle:enabledStyle);
}
//渲染左侧折叠歌单
void MainWindow::renderPlaylistsTree()
{
    if(!m_treePlaylists) return;
    m_treePlaylists->clear();//清空旧的
    //我创建的歌单部分 (带高颜值新建按钮版)
    QTreeWidgetItem *createdGroup = new QTreeWidgetItem(m_treePlaylists);
    createdGroup->setExpanded(true);//默认展开

    //标题 + 弹簧 + 按钮
    QWidget *headerWidget = new QWidget(this);
    QHBoxLayout *headerLayout = new QHBoxLayout(headerWidget);
    headerLayout->setContentsMargins(0, 0, 10, 0); // 右侧稍微留点边距

    // 标题文本
    QLabel *headerLabel = new QLabel("我创建的歌单", headerWidget);
    QFont font = headerLabel->font();
    font.setBold(true);
    headerLabel->setFont(font);
    headerLabel->setStyleSheet("color: #cccccc;"); // 根据你的主题稍作美化

    // 加号按钮
    QPushButton *btnAdd = new QPushButton("+", headerWidget);
    btnAdd->setFixedSize(20, 20);
    btnAdd->setCursor(Qt::PointingHandCursor);
    btnAdd->setStyleSheet(
        "QPushButton { color: #808080; font-size: 16px; font-weight: bold; background: transparent; border: none; border-radius: 4px; }"
        "QPushButton:hover { color: #ffffff; background-color: rgba(255,255,255,0.1); }"
        );

    // 拼装表头
    headerLayout->addWidget(headerLabel);
    headerLayout->addStretch();
    headerLayout->addWidget(btnAdd);

    m_treePlaylists->setItemWidget(createdGroup, 0, headerWidget);

    // 绑定加号按钮的点击事件，呼出新建弹窗
    connect(btnAdd, &QPushButton::clicked, this, [=](){
        NewPlaylistDialog dlg(this);
        if(dlg.exec() == QDialog::Accepted) {
            QString playlistName = dlg.getPlaylistName();
            if(!playlistName.isEmpty()) {
                qDebug() << "🚀 准备向云端申请创建歌单：" << playlistName;
                CloudMusicApi::instance()->createPlaylist(playlistName);
            }
        }
    });
    // 遍历渲染具体的子歌单
    for(const QJsonObject &plObj : m_createdPlaylists){
        QTreeWidgetItem *childItem = new QTreeWidgetItem(createdGroup);
        childItem->setText(0, "🎵 " + plObj["name"].toString());
        //歌单的ID保存在节点里面
        childItem->setData(0,Qt::UserRole,plObj["id"].toVariant().toLongLong());
    }
    // 我收藏的歌单
    QTreeWidgetItem *collectedGroup = new QTreeWidgetItem(m_treePlaylists);
    collectedGroup->setText(0,"收藏的歌单");
    collectedGroup->setFont(0,font); //加粗
    collectedGroup->setExpanded(true);

    for(const QJsonObject &plObj : m_collectedPlaylists){
        QTreeWidgetItem *childItem = new QTreeWidgetItem(collectedGroup);
        childItem->setText(0, "🎵 " + plObj["name"].toString());
        childItem->setData(0, Qt::UserRole, plObj["id"].toVariant().toLongLong());
    }
}
