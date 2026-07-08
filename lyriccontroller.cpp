#include "lyriccontroller.h"

LyricController* LyricController::instance()
{
    static LyricController ins;
    return &ins;
}

LyricController::LyricController(QObject *parent) : QObject(parent) {}

void LyricController::loadLyric(const QString &lrcText)
{
    m_currentRow = -1; // 切歌时，重置高亮行号

    if (lrcText.isEmpty()) {
        emit clearUI("纯音乐，请欣赏");
        m_currentLyrics.clear();
        return;
    }

    // 清空 UI，准备加载新歌词
    emit clearUI("");

    // 解析出新的哈希表
    m_parser.parse(lrcText);
    m_currentLyrics = m_parser.getLyrics();

    // 发射给 UI 去生成 QListWidgetItem
    emit lyricsReady(m_currentLyrics);
}

void LyricController::updatePosition(qint64 position)
{
    if (m_currentLyrics.isEmpty()) return;

    int row = 0;
    int targetRow = -1;
    qint64 offset = 300; // 300毫秒的提前量

    // 纯粹的数学比对逻辑
    for (auto it = m_currentLyrics.begin(); it != m_currentLyrics.end(); ++it) {
        if (position + offset >= it.key()) {
            targetRow = row;
        } else {
            break;
        }
        row++;
    }

    // 只有当行号发生真正的变化时，才通知 UI 滚动（极大地节省了 CPU 性能！）
    if (targetRow != -1 && targetRow != m_currentRow) {
        m_currentRow = targetRow;
        emit currentLineChanged(m_currentRow);
    }
}
