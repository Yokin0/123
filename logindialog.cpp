#include "logindialog.h"
#include "cloudmusicapi.h"
#include <QByteArray>
#include <QPixmap>
#include <QDebug>

LoginDialog::LoginDialog(QWidget *parent):QDialog(parent)
{
    initUI();
    initConnections();
    //弹窗一出来，立刻去请求二维码
    refreshQrCode();
}

LoginDialog::~LoginDialog()
{
    if(m_pollTimer->isActive()){
        m_pollTimer->stop();
    }
}

void LoginDialog::initUI()
{
    this->setWindowTitle("扫码登录");
    this->setFixedSize(300,500);
    this->setStyleSheet("QDialog{ background-color: #2b2b2b; }");

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setAlignment(Qt::AlignCenter);
    mainLayout->setSpacing(20);

    //二维码显示区
    m_labelQrCode = new QLabel(this);
    m_labelQrCode->setFixedSize(200,200);
    m_labelQrCode->setStyleSheet("background-color: #ffffff; color: #000000;border-radius: 10px;");
    m_labelQrCode->setAlignment(Qt::AlignCenter);
    m_labelQrCode->setText("正在获取二维码");

    //状态提示文字
    m_labelStatus = new QLabel("请打开网易云App扫码",this);
    m_labelStatus->setStyleSheet("color:#d0d0d0;font-size:14px;font-weight:bold;");
    m_labelStatus->setAlignment(Qt::AlignCenter);

    mainLayout->addWidget(m_labelQrCode);
    mainLayout->addWidget(m_labelStatus);

    //计时器,每两秒查询一次
    m_pollTimer = new QTimer(this);
    m_pollTimer->setInterval(2000);
}

void LoginDialog::initConnections()
{
    CloudMusicApi *api = CloudMusicApi::instance();
    //拿到key之后，去换取真正的图片数据，并开启计时器
    connect(api, &CloudMusicApi::qrKeyFetched, this, [=](const QString &key){
        m_currentKey = key;
        api->getLogininQrImage(key);
        m_pollTimer->start();//开始不断检查有没有人扫码
    });
    //拿到 base64格式的二维码图片，渲染到界面上
    connect(api, &CloudMusicApi::qrImageFetched, this, [=](const QString &base64Str){

        QString pureBase64 = base64Str;
        //直接寻找逗号，一刀切掉前面的所有协议头
        int commaIndex = pureBase64.indexOf(",");
        if (commaIndex != -1) {
            pureBase64 = pureBase64.mid(commaIndex + 1);
        }
        //无情剔除所有换行符、回车符和空格（防止 JSON 解析带来的干扰）
        pureBase64 = pureBase64.remove('\n').remove('\r').remove(' ');
        // Base64 纯文本推荐使用 toLatin1()
        QByteArray imgData = QByteArray::fromBase64(pureBase64.toLatin1());
        QPixmap pixmap;
        //强制指定格式：明白地告诉 Qt，这绝对是一张 PNG！
        if(pixmap.loadFromData(imgData, "PNG")) {
            // 解析成功，画上图片并清除原来的文字
            m_labelQrCode->setPixmap(pixmap.scaled(190, 190, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        } else {
            // 如果还失败，在 Qt 的控制台里大声报错！
            qDebug() << "❌ 致命错误：QPixmap 解析失败！清洗后的 Base64 前 100 字符为：" << pureBase64.left(100);
        }
    });
    //处理轮询计时器拿回来的状态码
    connect(api,&CloudMusicApi::qrStatusChecked,this,[=](int code,const QString &message, const QString &cookie){
        m_labelStatus->setText(message);//直接返回服务器的提示语

        QString displayMsg = message;
        if (displayMsg.isEmpty()) {
            if (code == 801) displayMsg = "等待扫码";
            else if (code == 802) displayMsg = "手机已扫码，请确认";
            else if (code == 803) displayMsg = "授权登录成功！";
            else if (code == 800) displayMsg = "二维码已过期，正在刷新...";
        }

        if(code == 800){
            m_pollTimer->stop();
            m_labelStatus->setText("二维码已过期，正在刷新。。。。");
            refreshQrCode();//自动重新获取
        }
        else if(code == 803){
            m_pollTimer->stop();
            api->setCookie(cookie);
            //发射成功信号，关闭窗口
            emit loginSuccess();
            this->accept();
        }
    });
    //定时器触发时，去检查状态
    connect(m_pollTimer,&QTimer::timeout,this,[=]{
        if(!m_currentKey.isEmpty()){
            api->checkQrStatus(m_currentKey);
        }
    });
}

void LoginDialog::refreshQrCode()
{
    CloudMusicApi::instance()->getLoginQrKey();
}

