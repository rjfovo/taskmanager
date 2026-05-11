cmake_minimum_required(VERSION 3.16)
project(taskmanager VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# 查找 Qt6
find_package(Qt6 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Qml
    Quick
    DBus
)

# 设置 Qt 策略
qt_policy(SET QTP0001 NEW)
qt_policy(SET QTP0004 NEW)

# ============================================================
# UI 客户端源文件
# ============================================================
set(CLIENT_SOURCES
    src/main.cpp
    src/dbusclient.cpp
)

set(CLIENT_HEADERS
    src/dbusclient.h
)

# QML 源文件
set(QML_SOURCES
    qml/main.qml
    qml/ProcessPage.qml
    qml/PerformancePage.qml
    qml/UserPage.qml
    qml/ServicePage.qml
    qml/ProcessItem.qml
    qml/ChartView.qml
    qml/CpuInfoPanel.qml
    qml/MemoryInfoPanel.qml
    qml/DiskInfoPanel.qml
    qml/NetworkInfoPanel.qml
    qml/GpuInfoPanel.qml
)

# ============================================================
# 守护进程源文件
# ============================================================
set(DAEMON_SOURCES
    src/daemonmain.cpp
    src/taskmanagerdaemon.cpp
)

set(DAEMON_HEADERS
    src/taskmanagerdaemon.h
)

# 设置可执行文件输出目录到 bin/
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# ============================================================
# 创建 UI 客户端可执行目标
# ============================================================
qt_add_executable(taskmanager
    ${CLIENT_SOURCES}
    ${CLIENT_HEADERS}
)

target_include_directories(taskmanager PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(taskmanager PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Qml
    Qt6::Quick
    Qt6::DBus
)

# 链接 FishUI 库
find_library(FISHUI_LIBRARY FishUI PATHS /usr/lib/x86_64-linux-gnu /usr/lib NO_DEFAULT_PATH)
if(FISHUI_LIBRARY)
    message(STATUS "Found FishUI library: ${FISHUI_LIBRARY}")
    target_link_libraries(taskmanager PRIVATE ${FISHUI_LIBRARY})
else()
    message(WARNING "FishUI library not found, building without FishUI")
endif()

# 将 QML 模块添加到可执行目标
qt_add_qml_module(taskmanager
    URI taskmanager
    VERSION 1.0
    QML_FILES ${QML_SOURCES}
)

# ============================================================
# 创建守护进程可执行目标
# ============================================================
qt_add_executable(taskmanagerd
    ${DAEMON_SOURCES}
    ${DAEMON_HEADERS}
)

target_include_directories(taskmanagerd PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(taskmanagerd PRIVATE
    Qt6::Core
    Qt6::DBus
)

# ============================================================
# 安装
# ============================================================
install(TARGETS taskmanager
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(TARGETS taskmanagerd
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
