#ifndef VOLUMECONTROLLER_H
#define VOLUMECONTROLLER_H

#include <QObject>
#include <QPushButton>
#include <QSlider>
#include <QTimer>

class VolumeController : public QObject
{
    Q_OBJECT
public:
    explicit VolumeController(QPushButton *volumeBtn, QWidget *mainWindow, QObject *parent = nullptr);

signals:
    void volumeChanged(float linearVolume);
protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    QPushButton *m_btn;//绑定的音量调节按钮
    QWidget *m_mainWindow;    // 主窗口
    QSlider *m_slider;        // 虚空捏造的滑动条
    QTimer *m_hideTimer;      // 防抖器
};

#endif // VOLUMECONTROLLER_H
