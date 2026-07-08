#include "cloudmusicapi.h"

#include <QJsonDocument>
#include <QJsonObject>//JSON对象{}
#include <QJsonArray>//JSON对象[]
#include <QDebug>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QDateTime>

CloudMusicApi* CloudMusicApi::instance()//单例模式下唯一实例指针
{
    static CloudMusicApi apiInstance;
    return &apiInstance;
}

CloudMusicApi::CloudMusicApi(QObject *parent):QObject(parent)
{
    networkManager = new QNetworkAccessManager(this);//构造函数中初始化网络管理器

    QSettings settings("MyMusicApp","CloudMusic");
    //启动时，从系统本地上读取上一次存下来的cookie
    m_cookie = settings.value("cookie","").toString();
    qDebug() << "🚪 启动时，播放器从本地读到的 Cookie 是：" << (m_cookie.isEmpty() ? "【空空如也，失忆了！】" : m_cookie);
}

CloudMusicApi::~CloudMusicApi(){}


QNetworkRequest CloudMusicApi::buildRequest(const QString &urlStr)
{
    QNetworkRequest request;
    QUrl url = urlStr;
    request.setUrl(url);
    //如果有cookie，说明已经登录，就塞到http请求里
    QString finalCookie = m_cookie;
    if (!finalCookie.isEmpty()) {
        if (!finalCookie.contains("os=pc")) {
            // 🚨 同样保证分号后面有空格
            if (!finalCookie.endsWith("; ")) {
                if (finalCookie.endsWith(";")) {
                    finalCookie += " "; // 补个空格
                } else {
                    finalCookie += "; ";
                }
            }
            finalCookie += "os=pc;";
        }
        request.setRawHeader("Cookie", finalCookie.toUtf8());
    }
    //伪装成User-Agent
    request.setRawHeader("User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/114.0.0.0 Safari/537.36");
    //破解防盗链
    request.setRawHeader("Referer", "https://music.163.com/");
    return request;
}

void CloudMusicApi::searchSong(const QString &keyword, int page)
{
    if(keyword.trimmed().isEmpty()) return;

    QString timestamp = QString::number(QDateTime::currentMSecsSinceEpoch());
    QString encodedKeyword = QUrl::toPercentEncoding(keyword.trimmed());
    QString encodedCookie = QUrl::toPercentEncoding(m_cookie);

    // 🚨 分页算法
    int limit = 30;
    int offset = (page - 1) * limit;

    // 拼接带有 limit 和 offset 的完整 /cloudsearch 接口
    QString urlStr = QString("%1/cloudsearch?keywords=%2&type=1&limit=%3&offset=%4&timestamp=%5&cookie=%6")
                         .arg(BASE_URL).arg(encodedKeyword).arg(limit).arg(offset).arg(timestamp).arg(encodedCookie);

    QNetworkReply *reply = networkManager->get(buildRequest(urlStr));

    // 🌟 核心：直接用 Lambda 就地处理返回结果，这样就能完美记住当前的 page 是多少！
    connect(reply, &QNetworkReply::finished, this, [=](){
        if(reply->error() == QNetworkReply::NoError) {
            QByteArray data = reply->readAll();
            QJsonObject root = QJsonDocument::fromJson(data).object();

            QJsonObject resultObj = root.value("result").toObject();
            QJsonArray songsArray = resultObj.value("songs").toArray();

            // 获取网易云返回的搜索总数
            int totalCount = resultObj.value("songCount").toInt();

            QList<CloudSong> songList;
            for(int i = 0; i < songsArray.size(); ++i) {
                QJsonObject songObj = songsArray[i].toObject();
                CloudSong song;
                song.id = songObj["id"].toInteger();
                song.name = songObj["name"].toString();

                QJsonArray arArray = songObj["ar"].toArray();
                if(!arArray.isEmpty()) {
                    song.artist = arArray[0].toObject()["name"].toString();
                    song.artistId = arArray[0].toObject()["id"].toInteger();
                }

                QJsonObject alObj = songObj["al"].toObject();
                song.album = alObj["name"].toString();
                song.albumId = alObj["id"].toInteger();
                song.coverUrl = alObj["picUrl"].toString();

                songList.append(song);
            }

            // 🚨 完美契合 3 个参数的信号发射！
            emit searchFinished(songList, totalCount, page);

        } else {
            emit searchError("网络异常");
        }
        reply->deleteLater();
    });
}

void CloudMusicApi::getLyric(long long songId)
{
    QString urlStr = QString("http://localhost:3000/lyric?id=%1").arg(songId);
    QNetworkRequest request((QUrl(urlStr)));
    QNetworkReply *reply = networkManager->get(request);

    connect(reply, &QNetworkReply::finished, this, [=](){
        if(reply->error() == QNetworkReply::NoError){
            QByteArray data = reply->readAll();
            QJsonObject root = QJsonDocument::fromJson(data).object();
            QString lrcText = root.value("lrc").toObject().value("lyric").toString();
            emit lyricFetched(lrcText);
        }else{
            emit lyricFetched(" ");
        }
        reply->deleteLater();
    });
}

void CloudMusicApi::getSongUrl(long long songId)
{
    QString timestamp = QString::number(QDateTime::currentMSecsSinceEpoch());

    // 1. 将内存里清洗好的 m_cookie 进行转码
    QString encodedCookie = QUrl::toPercentEncoding(m_cookie);

    // 2. 🚨 重点：在网址后面把 &cookie=%4 明确补上！
    QString urlStr = QString("%1/song/url/v1?id=%2&level=exhigh&timestamp=%3&cookie=%4")
                         .arg(BASE_URL).arg(songId).arg(timestamp).arg(encodedCookie);

    QNetworkReply *reply = networkManager->get(buildRequest(urlStr));

    connect(reply, &QNetworkReply::finished, this, [=]() {
        if (reply->error() == QNetworkReply::NoError) {
            QByteArray responseData = reply->readAll();
            QJsonDocument doc = QJsonDocument::fromJson(responseData);
            QJsonArray dataArray = doc.object()["data"].toArray();

            if (!dataArray.isEmpty()) {
                QJsonObject songObj = dataArray[0].toObject();
                QString realAudioUrl = songObj["url"].toString();

                if (!realAudioUrl.isEmpty()) {
                    qDebug() << "🎵 异步获取 VIP 链接成功，发射信号:" << realAudioUrl;
                    // 🌟 这里点火！信号发射出去，MainWindow 就会收到并传给 AudioPlayerManager
                    emit songUrlFetched(realAudioUrl);
                } else {
                    qDebug() << "❌ 接口返回的 URL 是空的！";
                }
            }
        }
        reply->deleteLater();
    });
}

void CloudMusicApi::getArtistAlbums(long long artistId)
{
    QString urlStr = QString("http://localhost:3000/artist/album?id=%1&limit=50").arg(artistId);
    QUrl url(urlStr);
    QNetworkRequest request(url);
    QNetworkReply *reply = networkManager->get(request);

    connect(reply,&QNetworkReply::finished, this, [=](){
        if(reply->error() != QNetworkReply::NoError){
            reply->deleteLater();
            return;
        }

        QByteArray data = reply->readAll();
        QJsonObject root = QJsonDocument::fromJson(data).object();
        QJsonArray hotAlbums = root.value("hotAlbums").toArray();

        QList<CloudAlbum> albumList;
        for(int i = 0;i<hotAlbums.size();++i)
        {
            QJsonObject albumObj = hotAlbums.at(i).toObject();
            CloudAlbum album;
            album.id=albumObj.value("id").toInteger();
            album.name=albumObj.value("name").toString();
            album.picUrl=albumObj.value("picUrl").toString();
            albumList.append(album);
        }

        emit artistAlbumsFetched(albumList);
        reply->deleteLater();
    });
}

void CloudMusicApi::getAlbumSongs(long long albumId)
{
    QString urlStr = QString("http://localhost:3000/album?id=%1").arg(albumId);
    QUrl url(urlStr);
    QNetworkRequest request(url);
    QNetworkReply *reply=networkManager->get(request);

    connect(reply, &QNetworkReply::finished,this,[=](){
        if(reply->error() != QNetworkReply::NoError){
            reply->deleteLater();
            return;
        }

        QByteArray data = reply->readAll();
        QJsonObject root = QJsonDocument::fromJson(data).object();
        QJsonArray songsArray = root.value("songs").toArray();

        QList<CloudSong> songList;
        for(int i = 0;i<songsArray.size();++i)
        {
            QJsonObject songObj=songsArray.at(i).toObject();
            CloudSong song;
            song.id = songObj.value("id").toInteger();
            song.name = songObj.value("name").toString();

            QJsonArray arArray = songObj.value("ar").toArray();
            if(!arArray.isEmpty())
            {
                song.artist = arArray.at(0).toObject().value("name").toString();
                song.artistId = arArray.at(0).toObject().value("id").toInteger();
            }

            QJsonObject alObj = songObj.value("al").toObject();
            song.album = alObj.value("name").toString();
            song.albumId = alObj.value("id").toInteger();
            song.coverUrl = alObj.value("picUrl").toString();
            song.playUrl = QString("http://music.163.com/song/media/outer/url?id=%1.mp3").arg(song.id);
            songList.append(song);
        }
        emit albumSongsFetched(albumId, songList);
        reply->deleteLater();
    });
}
//获取轮播图
void CloudMusicApi::getBanners()
{
    QNetworkReply *reply = networkManager->get(buildRequest("http://localhost:3000/banner"));

    connect(reply, &QNetworkReply::finished,this,[=](){
        if(reply->error() == QNetworkReply::NoError){
            QByteArray data = reply->readAll();
            QJsonObject root = QJsonDocument::fromJson(data).object();
            QJsonArray bannersArray = root.value("banners").toArray();

            QList<CloudBanner> bannerList;
            for(int i=0;i<bannersArray.size();++i)
            {
                QJsonObject obj = bannersArray.at(i).toObject();
                CloudBanner banner;
                banner.imageUrl = obj.value("imageUrl").toString();
                banner.targetId = obj.value("targetId").toInt();
                bannerList.append(banner);
            }
            emit bannersFetched(bannerList);
        }
        reply->deleteLater();
    });
}
//获取推荐歌单
void CloudMusicApi::getPersonalizedPlaylists(int limit)
{
    QString timestamp = QString::number(QDateTime::currentMSecsSinceEpoch());
    QString encodedCookie = QUrl::toPercentEncoding(m_cookie);
    QString urlStr = QString("%1/personalized?limit=%2&timestamp=%3&cookie=%4")
                        .arg(BASE_URL).arg(limit).arg(timestamp).arg(encodedCookie);
    QNetworkReply *reply = networkManager->get(buildRequest(urlStr));

    connect(reply, &QNetworkReply::finished,this,[=](){
        if(reply->error() == QNetworkReply::NoError)
        {
            QByteArray data = reply->readAll();
            QJsonObject root = QJsonDocument::fromJson(data).object();
            QJsonArray resultArray = root.value("result").toArray();

            QList<CloudPlaylist> playlistList;
            for(int i = 0; i < resultArray.size(); ++i)
            {
                QJsonObject obj = resultArray.at(i).toObject();
                CloudPlaylist playlist;
                playlist.id = obj.value("id").toInteger();
                // 这一次，这里将拿到 "今天从《xxx》听起|私人雷达"
                playlist.name = obj.value("name").toString();
                playlist.picUrl = obj.value("picUrl").toString();
                playlist.playCount = static_cast<long long>(obj.value("playCount").toDouble());

                playlistList.append(playlist);
            }
            emit personalizedPlaylistFetched(playlistList);
        }else {
            qDebug() << "获取每日推荐歌单失败：" << reply->errorString();
        }
        reply->deleteLater();
    });
}


//获取歌单歌曲
void CloudMusicApi::getPlaylistSongs(long long playlistId)
{
    QString timestamp = QString::number(QDateTime::currentMSecsSinceEpoch());
    QString encodedCookie = QUrl::toPercentEncoding(m_cookie);

    // 🚨 核心绝杀：强行在网址尾部挂载 cookie
    QString urlStr = QString("%1/playlist/track/all?id=%2&timestamp=%3&cookie=%4")
                         .arg(BASE_URL).arg(playlistId).arg(timestamp).arg(encodedCookie);

    QNetworkReply *reply = networkManager->get(buildRequest(urlStr));
    connect(reply, &QNetworkReply::finished,this,[=]{
        if(reply->error() == QNetworkReply::NoError)
        {
            QByteArray data = reply->readAll();
            QJsonDocument doc = QJsonDocument::fromJson(data);
            QJsonObject rootObj = doc.object();
            QJsonArray songsArrary = rootObj["songs"].toArray();

            QList<CloudSong> songList;
            //遍历解析每一首歌
            for(int i = 0;i<songsArrary.size();++i)
            {
                QJsonObject songObj = songsArrary[i].toObject();
                CloudSong song;
                song.id = songObj["id"].toInteger();
                song.name = songObj["name"].toString();
                //解析歌手信息
                QJsonArray arArray = songObj["ar"].toArray();
                if(!arArray.isEmpty())
                {
                    QJsonObject artistObj = arArray[0].toObject();
                    song.artist = artistObj["name"].toString();
                    song.artistId = artistObj["id"].toInteger();
                }
                //解析专辑与封面信息
                QJsonObject alObj = songObj["al"].toObject();
                song.album = alObj["name"].toString();
                song.albumId = alObj["id"].toInteger();
                song.coverUrl = alObj["picUrl"].toString();
                //song.playUrl = QString("https://music.163.com/song/media/outer/url?id=%1.mp3").arg(song.id);
                songList.append(song);
            }
            emit playlistSongsFetched(songList);
        }else{
            qDebug()<<"获取歌单失败："<<reply->errorString();
        }
        reply->deleteLater();
    });
}

//歌单细节
void CloudMusicApi::getPlaylistDetail(long long id)
{
    QString timestamp = QString::number(QDateTime::currentMSecsSinceEpoch());
    QString encodedCookie = QUrl::toPercentEncoding(m_cookie);

    // 🚨 强行挂载 cookie
    QString urlStr = QString("%1/playlist/detail?id=%2&timestamp=%3&cookie=%4")
                         .arg(BASE_URL).arg(id).arg(timestamp).arg(encodedCookie);

    QNetworkReply *reply = networkManager->get(buildRequest(urlStr));
    connect(reply, &QNetworkReply::finished,this,[=]{
        if(reply->error() == QNetworkReply::NoError)
        {
            QJsonObject rootObj = QJsonDocument::fromJson(reply->readAll()).object();
            QJsonObject playlistObj = rootObj["playlist"].toObject();

            CloudPlaylistDetail detail;
            detail.id = playlistObj["id"].toInteger();
            detail.name = playlistObj["name"].toString();
            detail.coverImgUrl = playlistObj["coverImgUrl"].toString();
            detail.description = playlistObj["description"].toString();
            detail.playCount = playlistObj["playCount"].toInteger();
            detail.trackCount = playlistObj["trackCount"].toInteger();

            //解析标签
            QJsonArray tagArray = playlistObj["tags"].toArray();
            QStringList tagList;
            for(int i=0;i<tagArray.size();++i){
                tagList<<tagArray[i].toString();
            }
            detail.tags = tagList.join("/");
            //解析创建者
            QJsonObject creatorObj = playlistObj["creator"].toObject();
            detail.creatorName = creatorObj["nickname"].toString();

            emit playlistDetailFetched(detail);
        }
        reply->deleteLater();
    });
}
//获取登录二维码的key
void CloudMusicApi::getLoginQrKey()
{
    QString timestamp = QString::number(QDateTime::currentMSecsSinceEpoch());
    QString urlStr = QString("%1/login/qr/key?timestamp=%2").arg(BASE_URL).arg(timestamp);
    QUrl url = urlStr;
    QNetworkRequest request(url);
    QNetworkReply *reply = networkManager->get(request);
    connect(reply, &QNetworkReply::finished,this,[=](){
        if(reply->error() == QNetworkReply::NoError){
            QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
            QJsonObject obj = doc.object();
            if(obj["code"].toInt() == 200){
                QString unikey = obj["data"].toObject()["unikey"].toString();
                emit qrKeyFetched(unikey);
            }
        }else{
            qDebug()<<"获取二维码key失败"<<reply->errorString();
        }
        reply->deleteLater();
    });
}
//用key换真正的二维码
void CloudMusicApi::getLogininQrImage(const QString &key)
{
    QString timestamp = QString::number(QDateTime::currentMSecsSinceEpoch());
    //qrimg=true让服务器待会base64的图片数据，省得自己去生成
    QString urlStr = QString("%1/login/qr/create?key=%2&qrimg=1&timestamp=%3")
                         .arg(BASE_URL).arg(key).arg(timestamp);
    QUrl url = urlStr;
    QNetworkRequest request(url);
    QNetworkReply *reply = networkManager->get(request);
    connect(reply,&QNetworkReply::finished,this,[=](){
        if(reply->error() == QNetworkReply::NoError){
            QByteArray responseData = reply->readAll();
            QJsonDocument doc = QJsonDocument::fromJson(responseData);
            QJsonObject obj = doc.object();
            if(obj["code"].toInt() == 200){
                QString qrimg = obj["data"].toObject()["qrimg"].toString();
                qDebug() << "获取到二维码的数据长度：" << qrimg.length();
                if (qrimg.isEmpty()) {
                    qDebug() << "❌ 糟糕，API 并没有返回 qrimg 字段！原始返回数据：" << QString::fromUtf8(responseData);
                }
                emit qrImageFetched(qrimg);
            }
        }else{
            qDebug()<<"获取二维码图片失败:"<<reply->errorString();
        }
        reply->deleteLater();
    });
}
// 轮询检查二维码状态
void CloudMusicApi::checkQrStatus(const QString &key)
{
    QString timestamp = QString::number(QDateTime::currentMSecsSinceEpoch());
    QString urlStr = QString("%1/login/qr/check?key=%2&timestamp=%3")
                         .arg(BASE_URL).arg(key).arg(timestamp);
    QUrl url = urlStr;
    QNetworkRequest request(url);
    QNetworkReply *reply = networkManager->get(request);

    connect(reply, &QNetworkReply::finished, this, [=](){
        if(reply->error() == QNetworkReply::NoError){
            QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
            QJsonObject obj = doc.object();
            int code = obj["code"].toInt();
            QString message = obj["message"].toString();
            QString rawCookie = obj["cookie"].toString(); // 拿到原始脏 Cookie
            // 如果登录成功，立刻清洗并保存 cookie
            if(code == 803){
                // 🌟 终极核心清洗机：利用 QMap 去重并剔除多余属性
                QString cleanCookie = "";
                QMap<QString, QString> cookieMap;

                QStringList parts = rawCookie.split(";;"); // 按双分号切开每条独立记录
                for (const QString &part : parts) {
                    QStringList attributes = part.split(";");
                    if (!attributes.isEmpty()) {
                        QString kv = attributes.first().trimmed(); // 拿到类似 MUSIC_U=xxx
                        int eqIdx = kv.indexOf('=');
                        if (eqIdx > 0) {
                            QString k = kv.left(eqIdx).trimmed();
                            QString v = kv.mid(eqIdx + 1).trimmed();
                            cookieMap[k] = v; // 存入字典，名字相同的会自动覆盖，绝不重复！
                        }
                    }
                }
                // 把去重后的完美键值对重新拼装
                for (auto it = cookieMap.begin(); it != cookieMap.end(); ++it) {
                    cleanCookie += it.key() + "=" + it.value() + "; ";
                }
                // 把洗干净的 Cookie 存入内存和本地
                m_cookie = cleanCookie;
                QSettings settings("MyMusicApp", "CloudMusic");
                settings.setValue("cookie", m_cookie);

                qDebug() << "✨ 洗完澡并去重后的终极 Cookie:" << m_cookie;

                // 🚨 注意：发射信号时，传给 UI 的也是洗干净的 cleanCookie
                emit qrStatusChecked(code, message, cleanCookie);
            } else {
                // 如果是 801 (等待扫码) 或 802 (等待确认)，正常发射原始信号
                emit qrStatusChecked(code, message, rawCookie);
            }
        } else {
            qDebug() << "检查二维码状态失败：" << reply->errorString();
        }
        reply->deleteLater();
    });
}

void CloudMusicApi::getLoginStatus()
{
    QString timestamp = QString::number(QDateTime::currentMSecsSinceEpoch());
    QString urlStr = QString("%1/login/status?timestamp=%2").arg(BASE_URL).arg(timestamp);

    QNetworkReply *reply = networkManager->get(buildRequest(urlStr));

    connect(reply, &QNetworkReply::finished, this, [=]() {
        if (reply->error() == QNetworkReply::NoError) {
            QByteArray responseData = reply->readAll();
            qDebug() << "📡 /login/status 云端返回数据：" << responseData; // 🌟 核心破案线索

            QJsonDocument doc = QJsonDocument::fromJson(responseData);
            QJsonObject dataObj = doc.object()["data"].toObject();
            QJsonObject profileObj = dataObj["profile"].toObject();

            // 只要网易云承认我们有 profile 数据，就代表登录有效！
            if (!profileObj.isEmpty()) {
                QString avatarUrl = profileObj["avatarUrl"].toString();
                QString nickname = profileObj["nickname"].toString();
                long long userId = profileObj["userId"].toVariant().toLongLong();

                qDebug() << "✅ 免密验证大成功！欢迎回来：" << nickname;
                emit userInfoFetchecd(avatarUrl, nickname, userId);
            } else {
                qDebug() << "❌ 完蛋，网易云不认这个 Cookie，里面没有 profile 数据！";
            }
        } else {
            qDebug() << "❌ 网络请求直接崩溃：" << reply->errorString();
        }
        reply->deleteLater();
    });
}

//获取用户的所有歌单
void CloudMusicApi::getUserPlaylists(long long uid)
{
    QString timestamp = QString::number(QDateTime::currentMSecsSinceEpoch());
    QString encodedCookie = QUrl::toPercentEncoding(m_cookie);

    // 🚨 同样强行挂在 URL 后面
    QString urlStr = QString("%1/user/playlist?uid=%2&limit=30&timestamp=%3&cookie=%4")
                         .arg(BASE_URL).arg(uid).arg(timestamp).arg(encodedCookie);

    QNetworkReply *reply = networkManager->get(buildRequest(urlStr));
    connect(reply, &QNetworkReply::finished,this,[=](){
        if(reply->error() == QNetworkReply::NoError){
            QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
            QJsonArray playlistArray = doc.object()["playlist"].toArray();

            QList<QJsonObject> playlists;
            for(int i=0;i<playlistArray.size();i++){
                playlists.append(playlistArray[i].toObject());
            }
            emit userPlaylistsFetched(playlists);
        }
        reply->deleteLater();
    });
}

//获取喜欢的歌曲ID列表
// 获取喜欢的歌曲 ID 列表 (完美不掉线版)
void CloudMusicApi::getLikelist(long long uid)
{
    QString timestamp = QString::number(QDateTime::currentMSecsSinceEpoch());

    // 🌟 将内存里的 m_cookie 进行 URL 安全编码
    QString encodedCookie = QUrl::toPercentEncoding(m_cookie);

    // 🚨 强行把 cookie 挂在 URL 尾巴上，防止被 Qt 底层 CookieJar 覆盖抹杀！
    QString urlStr = QString("%1/likelist?uid=%2&timestamp=%3&cookie=%4")
                         .arg(BASE_URL).arg(uid).arg(timestamp).arg(encodedCookie);

    QNetworkReply *reply = networkManager->get(buildRequest(urlStr));
    connect(reply, &QNetworkReply::finished,this,[=](){
        if(reply->error() == QNetworkReply::NoError){
            QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
            QJsonArray idsArray = doc.object()["ids"].toArray();
            QList<long long> ids;
            for(int i=0;i<idsArray.size();i++){
                ids.append(idsArray[i].toVariant().toLongLong());
            }
            emit likelistFetched(ids); // 发射红心数据
        }
        reply->deleteLater();
    });
}
//喜欢/取消 某首歌曲
void CloudMusicApi::likeSong(long long songId, bool like)
{
    QString timestamp = QString::number(QDateTime::currentMSecsSinceEpoch());
    QString encodedCookie = QUrl::toPercentEncoding(m_cookie);
    QString likeStr = like ? "true" : "false";

    // 🚨 必须带上 timestamp 防缓存，必须带上 cookie 验明真身！
    QString urlStr = QString("%1/like?id=%2&like=%3&timestamp=%4&cookie=%5")
                         .arg(BASE_URL).arg(songId).arg(likeStr).arg(timestamp).arg(encodedCookie);

    QNetworkReply *reply = networkManager->get(buildRequest(urlStr));
    connect(reply, &QNetworkReply::finished,this,[=](){
        if(reply->error() == QNetworkReply::NoError){
            QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
            if(doc.object()["code"].toInt() == 200){
                emit songLikeStatus(songId,like);
            }
        }
    });
}

void CloudMusicApi::logout()
{
    m_cookie="";//销毁内存里面的身份凭证
    //抹除本地硬盘记录
    QSettings settings("MyMusicApp","CloudMusic");
    settings.remove("cookie");

    settings.remove("userId");     // 🌟 新增
    settings.remove("nickname");   // 🌟 新增
    settings.remove("avatarUrl");  // 🌟 新增
    //向服务器发送下线通知
    QString timestamp = QString::number(QDateTime::currentMSecsSinceEpoch());
    QString urlStr = QString("%1/logout?timestamp=%2").arg(BASE_URL).arg(timestamp);
    networkManager->get(buildRequest(urlStr));
}

// 🌟 新增：程序启动时直接调用的强行复活函数
void CloudMusicApi::loadLocalUser()
{
    QSettings settings("MyMusicApp", "CloudMusic");
    // 只要有 Cookie 且存了 ID，直接跳过网络验证，瞬间满血复活！
    if (!m_cookie.isEmpty() && settings.contains("userId")) {
        QString avatarUrl = settings.value("avatarUrl").toString();
        QString nickname = settings.value("nickname").toString();
        long long userId = settings.value("userId").toLongLong();

        qDebug() << "✅ 从本地缓存极速恢复登录状态！跳过云端验证！";
        emit userInfoFetchecd(avatarUrl, nickname, userId);
    } else {
        getLoginStatus(); // 如果没有本地数据，再去走网络
    }
}

//拉取歌曲评论
void CloudMusicApi::getMusicComments(long long songId)
{
    QString urlStr = QString("%1/comment/music?id=%2&limit=20").arg(BASE_URL).arg(songId);
    QNetworkReply *reply = networkManager->get(buildRequest(urlStr));

    connect(reply, &QNetworkReply::finished,this,[=](){
        if(reply->error() == QNetworkReply::NoError){
            QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
            emit musicCommentsFetched(doc.object());
        }
        reply->deleteLater();
    });
}
//拉取包含这首歌的推荐歌单
void CloudMusicApi::getSimiPlaylists(long long songId)
{
    QString urlStr = QString("%1/simi/playlist?id=%2").arg(BASE_URL).arg(songId);
    QNetworkReply *reply = networkManager->get(buildRequest(urlStr));

    connect(reply, &QNetworkReply::finished,this,[=](){
        if(reply->error() == QNetworkReply::NoError){
            QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
            QJsonArray playlists = doc.object()["playlists"].toArray();
            emit simiPlaylistsFetch(playlists);
        }
        reply->deleteLater();
    });
}
// 获取每日推荐
void CloudMusicApi::getDailyRecommendSongs()
{
    QString timestamp = QString::number(QDateTime::currentMSecsSinceEpoch());
    QString encodedCookie = QUrl::toPercentEncoding(m_cookie);

    QString urlStr = QString("%1/recommend/songs?timestamp=%2&cookie=%3")
                         .arg(BASE_URL).arg(timestamp).arg(encodedCookie);

    QNetworkReply *reply = networkManager->get(buildRequest(urlStr));

    connect(reply, &QNetworkReply::finished, this, [=]() {
        if (reply->error() == QNetworkReply::NoError) {
            QByteArray data = reply->readAll();
            QJsonObject root = QJsonDocument::fromJson(data).object();
            // 每日推荐歌曲的数据藏在 data -> dailySongs 里面
            QJsonArray dailySongs = root.value("data").toObject().value("dailySongs").toArray();

            QList<CloudSong> songList;
            for (int i = 0; i < dailySongs.size(); ++i) {
                QJsonObject songObj = dailySongs[i].toObject();
                CloudSong song;
                song.id = songObj["id"].toInteger();
                song.name = songObj["name"].toString();

                QJsonArray arArray = songObj["ar"].toArray();
                if (!arArray.isEmpty()) {
                    song.artist = arArray[0].toObject()["name"].toString();
                    song.artistId = arArray[0].toObject()["id"].toInteger();
                }
                QJsonObject alObj = songObj["al"].toObject();
                song.album = alObj["name"].toString();
                song.albumId = alObj["id"].toInteger();
                song.coverUrl = alObj["picUrl"].toString();
                songList.append(song);
            }
            emit dailyRecommendSongsFetched(songList);
        }
        reply->deleteLater();
    });
}

// 创建新歌单
void CloudMusicApi::createPlaylist(const QString &name)
{
    QString timestamp = QString::number(QDateTime::currentMSecsSinceEpoch());
    QString encodedCookie = QUrl::toPercentEncoding(m_cookie);
    // 歌单名字可能包含中文或空格，必须进行 URL 编码！
    QString encodedName = QUrl::toPercentEncoding(name);

    QString urlStr = QString("%1/playlist/create?name=%2&timestamp=%3&cookie=%4")
                         .arg(BASE_URL).arg(encodedName).arg(timestamp).arg(encodedCookie);

    QNetworkReply *reply = networkManager->get(buildRequest(urlStr));

    connect(reply, &QNetworkReply::finished, this, [=](){
        if(reply->error() == QNetworkReply::NoError) {
            QJsonObject root = QJsonDocument::fromJson(reply->readAll()).object();
            int code = root["code"].toInt();
            if(code == 200) {
                qDebug() << "🎉 云端歌单创建成功！";
                emit playlistCreated(true);
            } else {
                qDebug() << "❌ 云端歌单创建失败，错误码：" << code;
                emit playlistCreated(false);
            }
        } else {
            qDebug() << "❌ 创建歌单网络请求失败：" << reply->errorString();
            emit playlistCreated(false);
        }
        reply->deleteLater();
    });
}

void CloudMusicApi::addOrRemoveTrack(const QString &op, long long playlistId, long long songId)
{
    QString timestamp = QString::number(QDateTime::currentMSecsSinceEpoch());
    QString encodedCookie = QUrl::toPercentEncoding(m_cookie);

    // 🚨 核心网易云接口：op(操作类型), pid(歌单ID), tracks(歌曲ID)
    QString urlStr = QString("%1/playlist/tracks?op=%2&pid=%3&tracks=%4&timestamp=%5&cookie=%6")
                         .arg(BASE_URL).arg(op).arg(playlistId).arg(songId).arg(timestamp).arg(encodedCookie);

    QNetworkReply *reply = networkManager->get(buildRequest(urlStr));

    connect(reply, &QNetworkReply::finished, this, [=](){
        if(reply->error() == QNetworkReply::NoError) {
            QJsonObject root = QJsonDocument::fromJson(reply->readAll()).object();

            // 网易云返回的 code 有时在根目录，有时包裹在 body 内部
            int resCode = root.contains("code") ? root["code"].toInt() : root["status"].toObject()["code"].toInt();
            if(!root.contains("code") && root.contains("body")) {
                resCode = root["body"].toObject()["code"].toInt();
            }

            if(resCode == 200) {
                emit trackOpFinished(true, op, "操作成功！");
            } else {
                QString errMsg = root.contains("message") ? root["message"].toString() : "服务器拒绝请求";
                emit trackOpFinished(false, op, errMsg);
            }
        } else {
            emit trackOpFinished(false, op, "网络请求失败");
        }
        reply->deleteLater();
    });
}
