#ifndef CLICKABLELABEL_H
#define CLICKABLELABEL_H

#include <QLabel>
#include <QMouseEvent>

class ClickableLabel : public QLabel
{
    Q_OBJECT //涉及信号槽，必须带上这个宏

public:
    using QLabel::QLabel;

signals:
    void clicked();

protected:
    void mouseReleaseEvent(QMouseEvent *event) override{
        if(event -> button() == Qt::LeftButton){
            emit clicked();
        }
        QLabel::mouseReleaseEvent(event);
    }
};

#endif // CLICKABLELABEL_H
