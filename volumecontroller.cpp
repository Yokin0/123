#include "volumecontroller.h"
#include <QEvent>

VolumeController::VolumeController(QPushButton *volumeBtn, QWidget *mainWindow, QObject *parent)
    : QObject(parent), m_btn(volumeBtn), m_mainWindow(mainWindow)
{
    // 1. 徒手捏出滑动条（强行认主窗口为父对象，保证绝对坐标正确）
    m_slider = new QSlider(Qt::Vertical, m_mainWindow);
    m_slider->setRange(0, 100);
    m_slider->setValue(10); // 默认音量 10%
    m_slider->setFixedSize(30, 120);
    m_slider->setCursor(Qt::PointingHandCursor);
    m_slider->hide();

    // 2. 初始化防抖器
    m_hideTimer = new QTimer(this);
    m_hideTimer->setSingleShot(true);
    m_hideTimer->setInterval(200);
    connect(m_hideTimer, &QTimer::timeout, m_slider, &QSlider::hide);

    // 3. 安装专属监听器
    m_btn->installEventFilter(this);
    m_slider->installEventFilter(this);

    // 4. 将滑动条的 0-100 整数，换算成 0.0-1.0 的浮点数发射出去
    connect(m_slider, &QSlider::valueChanged, this, [=](int value){
        emit volumeChanged(value / 100.0f);
    });
}

// 极其干净的拦截逻辑，只处理自己的一亩三分地
bool VolumeController::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_btn || watched == m_slider) {
        if (event->type() == QEvent::Enter) {
            m_hideTimer->stop();

            if (watched == m_btn) {
                // 坐标系打击：直接向主窗口要绝对坐标
                QPoint btnPos = m_btn->mapTo(m_mainWindow, QPoint(0, 0));
                int x = btnPos.x() + (m_btn->width() - m_slider->width()) / 2;
                int y = btnPos.y() - m_slider->height() - 2;

                m_slider->move(x, y);
                m_slider->show();
                m_slider->raise();
            }
        } else if (event->type() == QEvent::Leave) {
            m_hideTimer->start();
        }
    }
    return QObject::eventFilter(watched, event);
}
