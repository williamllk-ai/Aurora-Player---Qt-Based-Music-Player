cmake_minimum_required(VERSION 3.19)

project(AuroraPlayer VERSION 1.1.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Multimedia
    MultimediaWidgets
)

set(AURORA_CORE_SOURCES
    src/model/track.cpp
    src/model/track.h
    src/model/playlist.cpp
    src/model/playlist.h
    src/model/playbackstrategy.cpp
    src/model/playbackstrategy.h
    src/services/libraryrepository.cpp
    src/services/libraryrepository.h
    src/lyrics/lrcparser.cpp
    src/lyrics/lrcparser.h
)

set(AURORA_APP_SOURCES
    src/main.cpp
    src/player/playercontroller.cpp
    src/player/playercontroller.h
    src/services/transcoder.cpp
    src/services/transcoder.h
    src/services/waveformanalyzer.cpp
    src/services/waveformanalyzer.h
    src/ui/lyricsrenderer.cpp
    src/ui/lyricsrenderer.h
    src/ui/lyricswidget.cpp
    src/ui/lyricswidget.h
    src/ui/waveformwidget.cpp
    src/ui/waveformwidget.h
    src/ui/turntablewidget.cpp
    src/ui/turntablewidget.h
    src/ui/videosurfacewidget.cpp
    src/ui/videosurfacewidget.h
    src/ui/mainwindow.cpp
    src/ui/mainwindow.h
    resources/resources.qrc
)

add_executable(${PROJECT_NAME}
    ${AURORA_CORE_SOURCES}
    ${AURORA_APP_SOURCES}
)

target_include_directories(${PROJECT_NAME} PRIVATE src)
target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Multimedia
    Qt6::MultimediaWidgets
)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic)
elseif(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4)
endif()

if(WIN32)
    set_target_properties(${PROJECT_NAME} PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_executable(AuroraCoreTests
        tests/test_core.cpp
        ${AURORA_CORE_SOURCES}
        src/services/waveformanalyzer.cpp
        src/services/waveformanalyzer.h
    )
    target_include_directories(AuroraCoreTests PRIVATE src)
    target_link_libraries(AuroraCoreTests PRIVATE
        Qt6::Core
        Qt6::Multimedia
        Qt6::Test
    )
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(AuroraCoreTests PRIVATE -Wall -Wextra -Wpedantic)
    elseif(MSVC)
        target_compile_options(AuroraCoreTests PRIVATE /W4)
    endif()
    add_test(NAME core COMMAND AuroraCoreTests)

    add_executable(AuroraWidgetTests
        tests/test_lyricswidget.cpp
        src/lyrics/lrcparser.cpp
        src/lyrics/lrcparser.h
        src/ui/lyricsrenderer.cpp
        src/ui/lyricsrenderer.h
        src/ui/lyricswidget.cpp
        src/ui/lyricswidget.h
        src/ui/turntablewidget.cpp
        src/ui/turntablewidget.h
        src/ui/videosurfacewidget.cpp
        src/ui/videosurfacewidget.h
    )
    target_include_directories(AuroraWidgetTests PRIVATE src)
    target_link_libraries(AuroraWidgetTests PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Widgets
        Qt6::MultimediaWidgets
        Qt6::Test
    )
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(AuroraWidgetTests PRIVATE -Wall -Wextra -Wpedantic)
    elseif(MSVC)
        target_compile_options(AuroraWidgetTests PRIVATE /W4)
    endif()
    add_test(NAME lyrics_widget COMMAND AuroraWidgetTests)
    set_tests_properties(lyrics_widget PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
        TIMEOUT 10
    )

    add_test(NAME gui_smoke COMMAND AuroraPlayer --smoke-test)
    set_tests_properties(gui_smoke PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_MULTIMEDIA_PREFERRED_PLUGINS=windows"
        TIMEOUT 15
    )
endif()

install(TARGETS ${PROJECT_NAME} RUNTIME DESTINATION bin)
