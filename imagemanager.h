#ifndef IMAGEMANAGER_H
#define IMAGEMANAGER_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QPixmap>

class ImageManager : public QObject
{
    Q_OBJECT
public:
    // 单例模式：全局只有一个下载队列
    static ImageManager* instance();

    // 接收下载任务：传入网址和表格的行号
    void loadCover(const QString &url, int row);

signals:
    // 任务完成信号：把加工好的图片和属于哪一行，一起打包发给 UI
    void coverLoaded(int row, const QPixmap &pixmap);

private:
    explicit ImageManager(QObject *parent = nullptr);
    QNetworkAccessManager *m_manager;
};

#endif // IMAGEMANAGER_H
