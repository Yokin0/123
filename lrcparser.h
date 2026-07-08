#ifndef LRCPARSER_H
#define LRCPARSER_H

#include <QString>
#include <QMap>

class LrcParser
{
public:
    LrcParser();

    bool parse(const QString &lrcText);//歌词转换为时间轴字典

    QMap<qint64, QString> getLyrics() const;//暴露给外面的只读字典，读时间，显示歌词

    void clear();//清空上一首歌词

private:
    QMap<qint64, QString> m_lyricsMap;
};

#endif // LRCPARSER_H
