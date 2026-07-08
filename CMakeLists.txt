cmake_minimum_required(VERSION 3.16)
project(AICodeAssistant VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# 查找 Qt 5 组件
find_package(Qt5 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Network
    Sql
)

# 源文件
set(SOURCES
    src/main.cpp

    # Core
    src/core/Message.cpp
    src/core/ChatSession.cpp
    src/core/AIService.cpp
    src/core/SSEClient.cpp
    src/core/DatabaseManager.cpp
    src/core/FileIndexer.cpp

    # UI
    src/ui/MainWindow.cpp
    src/ui/ChatWidget.cpp
    src/ui/ChatScrollPanel.cpp
    src/ui/ChatBubble.cpp
    src/ui/DocumentViewWidget.cpp
    src/ui/SessionListWidget.cpp
    src/ui/FileTreeWidget.cpp
    src/ui/MarkdownRenderer.cpp
    src/ui/CodeHighlighter.cpp
    src/ui/SettingsDialog.cpp

    # Utils
    src/utils/ThemeManager.cpp
)

set(HEADERS
    src/core/Message.h
    src/core/ChatSession.h
    src/core/AIService.h
    src/core/SSEClient.h
    src/core/DatabaseManager.h
    src/core/FileIndexer.h

    src/ui/MainWindow.h
    src/ui/ChatWidget.h
    src/ui/ChatScrollPanel.h
    src/ui/ChatBubble.h
    src/ui/DocumentViewWidget.h
    src/ui/SessionListWidget.h
    src/ui/FileTreeWidget.h
    src/ui/MarkdownRenderer.h
    src/ui/CodeHighlighter.h
    src/ui/SettingsDialog.h

    src/utils/ThemeManager.h
)

# 资源文件
set(RESOURCES
    resources/resources.qrc
)

# 创建可执行文件
add_executable(${PROJECT_NAME}
    ${SOURCES}
    ${HEADERS}
    ${RESOURCES}
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt5::Core
    Qt5::Gui
    Qt5::Widgets
    Qt5::Network
    Qt5::Sql
)

# Windows 隐藏控制台窗口
if(WIN32)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
endif()

# 安装规则
install(TARGETS ${PROJECT_NAME}
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
