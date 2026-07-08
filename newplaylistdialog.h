#ifndef NEWPLAYLISTDIALOG_H
#define NEWPLAYLISTDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>

class NewPlaylistDialog : public QDialog
{
    Q_OBJECT
public:
    explicit NewPlaylistDialog(QWidget *parent = nullptr);
    QString getPlaylistName() const; // 获取用户输入的歌单名

private:
    QLineEdit *m_nameInput;
    QPushButton *m_btnConfirm;
    QPushButton *m_btnCancel;
};

#endif // NEWPLAYLISTDIALOG_H
