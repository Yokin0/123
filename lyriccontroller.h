#ifndef LYRICCONTROLLER_H
#define LYRICCONTROLLER_H

#include <QObject>
#include <QMap>
#include "lrcparser.h"

class LyricController : public QObject
{
    Q_OBJECT
public:
    static LyricController* instance();

    // 装载文本、更新时间
    void loadLyric(const QString &lrcText);
    void updatePosition(qint64 position);

signals:
    void clearUI(const QString &message); // 清空界面并显示提示（
    void lyricsReady(const QMap<qint64, QString> &lyricsMap); // 歌词解析完毕，发给 UI 去画列表
    void currentLineChanged(int row); //高亮

private:
    explicit LyricController(QObject *parent = nullptr);

    LrcParser m_parser; // 解析器
    QMap<qint64, QString> m_currentLyrics; // 当前的歌词哈希表
    int m_currentRow = -1; // 记录当前行，防止同一行重复触发 UI 刷新
};

#endif // LYRICCONTROLLER_H
