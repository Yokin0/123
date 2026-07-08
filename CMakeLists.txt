cmake_minimum_required(VERSION 3.19)
project(CloudMusic LANGUAGES CXX)
set(CMAKE_AUTORCC ON)
find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Multimedia Network Sql)

qt_standard_project_setup()

qt_add_executable(CloudMusic
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    CloudSong.h
    cloudmusicapi.h cloudmusicapi.cpp
    lrcparser.h lrcparser.cpp
    ClickableLabel.h
    audioplayermanager.h audioplayermanager.cpp
    res.qrc
    volumecontroller.h volumecontroller.cpp
    imagemanager.h imagemanager.cpp
    lyriccontroller.h lyriccontroller.cpp
    playlistmanager.h playlistmanager.cpp
    databasemanager.h databasemanager.cpp
    playlistitemwidget.h playlistitemwidget.cpp
    bannerwidget.h bannerwidget.cpp
    playlistdetailpage.h playlistdetailpage.cpp
    logindialog.h logindialog.cpp
    lyricdetailpage.h lyricdetailpage.cpp
    newplaylistdialog.h newplaylistdialog.cpp


)

target_link_libraries(CloudMusic
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt::Multimedia
        Qt::Network
        Qt::Sql
)

include(GNUInstallDirs)

install(TARGETS CloudMusic
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET CloudMusic
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
