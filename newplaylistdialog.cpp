#include "newplaylistdialog.h"

NewPlaylistDialog::NewPlaylistDialog(QWidget *parent) : QDialog(parent)
{
    // 🌟 核心特效：去除系统默认边框，并允许背景半透明
    setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);
    setFixedSize(320, 180);

    // 主背景层（用来画圆角和暗黑磨砂感背景）
    QWidget *bgWidget = new QWidget(this);
    bgWidget->setObjectName("bgWidget");
    bgWidget->setFixedSize(320, 180);

    // 炫酷暗黑半透明 QSS
    bgWidget->setStyleSheet(
        "QWidget#bgWidget { background-color: rgba(30, 30, 30, 0.95); border: 1px solid rgba(255,255,255,0.1); border-radius: 12px; }"
        "QLabel { color: #ffffff; font-size: 16px; font-weight: bold; }"
        "QLineEdit { background-color: rgba(255,255,255,0.06); border: 1px solid rgba(255,255,255,0.1); border-radius: 6px; color: #fff; padding: 6px 10px; font-size: 14px; }"
        "QLineEdit:focus { border: 1px solid #FF4A4A; }" // 聚焦时变成网易红
        "QPushButton { border-radius: 6px; font-size: 14px; padding: 6px 15px; font-weight: bold; }"
        "QPushButton#btnConfirm { background-color: #FF4A4A; color: #ffffff; border: none; }"
        "QPushButton#btnConfirm:hover { background-color: #C83232; }"
        "QPushButton#btnCancel { background-color: transparent; color: #cccccc; border: 1px solid rgba(255,255,255,0.1); }"
        "QPushButton#btnCancel:hover { background-color: rgba(255,255,255,0.05); color: #fff; }"
        );

    QVBoxLayout *mainLayout = new QVBoxLayout(bgWidget);
    mainLayout->setContentsMargins(25, 20, 25, 20);
    mainLayout->setSpacing(15);

    QLabel *titleLabel = new QLabel("新建歌单", bgWidget);

    m_nameInput = new QLineEdit(bgWidget);
    m_nameInput->setPlaceholderText("请输入新歌单标题");
    m_nameInput->setMaxLength(40);

    // 按钮栏
    QWidget *btnBox = new QWidget(bgWidget);
    QHBoxLayout *btnLayout = new QHBoxLayout(btnBox);
    btnLayout->setContentsMargins(0, 0, 0, 0);
    btnLayout->setSpacing(15);

    m_btnCancel = new QPushButton("取消", btnBox);
    m_btnCancel->setObjectName("btnCancel");
    m_btnConfirm = new QPushButton("创建", btnBox);
    m_btnConfirm->setObjectName("btnConfirm");

    btnLayout->addStretch();
    btnLayout->addWidget(m_btnCancel);
    btnLayout->addWidget(m_btnConfirm);

    mainLayout->addWidget(titleLabel);
    mainLayout->addWidget(m_nameInput);
    mainLayout->addWidget(btnBox);

    // 信号绑定：点击直接结束对话框并返回状态
    connect(m_btnCancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_btnConfirm, &QPushButton::clicked, this, &QDialog::accept);
}

QString NewPlaylistDialog::getPlaylistName() const
{
    return m_nameInput->text().trimmed();
}
