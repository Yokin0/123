#include "imagemanager.h"

ImageManager* ImageManager::instance()
{
    static ImageManager ins;
    return &ins;
}

ImageManager::ImageManager(QObject *parent) : QObject(parent)
{
    m_manager = new QNetworkAccessManager(this);
}

void ImageManager::loadCover(const QString &url, int row)
{
    QString secureUrl = url;

    // 洗网址数据
    if(secureUrl.startsWith("https://")) {
        secureUrl.replace("https://","http://");
    }
    if(secureUrl.startsWith("//")) {
        secureUrl = "http:" + secureUrl;
    }

    QNetworkRequest request((QUrl(secureUrl)));
    request.setAttribute(QNetworkRequest::RedirectionTargetAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);

    QNetworkReply *reply = m_manager->get(request);

    connect(reply, &QNetworkReply::finished, this, [=]() {
        if (reply->error() == QNetworkReply::NoError) {
            QByteArray data = reply->readAll();
            QPixmap pixmap;

            if (pixmap.loadFromData(data)) {
                // 在底层就完成切割缩放，绝不把计算压力留给 UI
                QPixmap scaled = pixmap.scaled(50, 50, Qt::KeepAspectRatio, Qt::SmoothTransformation);

                // 发射信号：通知 UI 图片准备完毕！
                emit coverLoaded(row, scaled);
            }
        }
        reply->deleteLater();
    });
}
