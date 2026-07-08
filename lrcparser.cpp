#include "lrcparser.h"
#include <QRegularExpression>
#include <QStringList>

LrcParser::LrcParser() {}

void LrcParser::clear()
{
    m_lyricsMap.clear();
}

QMap<qint64, QString> LrcParser::getLyrics() const
{
    return m_lyricsMap;
}

bool LrcParser::parse(const QString &lrcText)
{
    clear();
    if(lrcText.isEmpty()) return false;
    //按照换行符换成一行一行的小数组
    QStringList lines = lrcText.split("\n", Qt::SkipEmptyParts );
    //正则表达式
    //找一个左中括号\[  接着是一串数字(\d+)是分钟 一个冒号:
    //一串数字(\d+)是秒 一个点\. 数字毫秒 (\d+) 然后右中括号
    QRegularExpression regex("\\[\\s*(\\d+):(\\d+)(?:[\\.:](\\d+))?\\s*\\]");

    for(const QString &line:lines){

        QRegularExpressionMatchIterator i = regex.globalMatch(line);//捕获这一行的所有时间戳
        if(!i.hasNext()) continue;//没有则跳过
        //把时间戳全部去掉，只保留文字
        QString cleanText = line;
        cleanText.remove(regex);
        cleanText = cleanText.trimmed();

        if(cleanText.isEmpty()) continue;//如果删掉时间戳之后变成了空行，也跳过

        //captured(0)是整个捕获组，captured(1)、captured(2)、captured(3)是第一个、第二个、第三个捕获组
        while(i.hasNext()){
            //提取出分、秒、毫秒，并转换成整数
            QRegularExpressionMatch match = i.next();
            int min = match.captured(1).toInt();
            int sec = match.captured(2).toInt();
            int ms = 0;
            QString msStr = match.captured(3);

            //算出歌词应该在几毫秒出现
            if(!msStr.isEmpty()){
                ms = msStr.toInt();
                if(msStr.length() == 2) ms *= 10;
                else if(msStr.length() == 1) ms *= 100;
            }
            qint64 totalTimeMs = (min * 60 * 1000) + (sec * 1000) + ms;
            //如果对唱歌曲，两句歌词在同一时间，另一句歌词加一
            while(m_lyricsMap.contains(totalTimeMs)){
                totalTimeMs++;
            }
            m_lyricsMap.insert(totalTimeMs, cleanText);
        }
    }
    return !m_lyricsMap.isEmpty();
}
