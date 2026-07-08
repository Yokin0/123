#ifndef LOGINDIALOG_H
#define LOGINDIALOG_H

#include <QDialog>
#include <QLabel>
#include <QTimer>
#include <QVBoxLayout>

class LoginDialog : public QDialog
{
    Q_OBJECT
public:
    explicit LoginDialog(QWidget *parent = nullptr);
    ~LoginDialog();

signals:
    void loginSuccess();//登录成功信号

private:
    QLabel *m_labelQrCode;//显示二维码图片
    QLabel *m_labelStatus;//显示“请扫码”、“已扫码等待确认”等状态
    QTimer *m_pollTimer;//轮询定时器
    QString m_currentKey;//显示当前二维码的key

    void initUI();
    void initConnections();
    void refreshQrCode();
};

#endif // LOGINDIALOG_H
