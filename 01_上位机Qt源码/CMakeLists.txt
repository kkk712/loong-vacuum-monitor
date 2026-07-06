cmake_minimum_required(VERSION 3.14)
project(SputterMeter VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# 查找 Qt5 组件
find_package(Qt5 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    SerialPort
    Charts
)

# 源文件
set(SOURCES
    main.cpp
    src/core/AdcInterpolation.cpp
    src/core/DataFilter.cpp
    src/core/VacuumCalculator.cpp
    src/communication/SerialPortManager.cpp
    src/communication/Protocol.cpp
    src/ui/MainWindow.cpp
    src/ui/GaugeWidget.cpp
    src/ui/ChartWidget.cpp
)

# 头文件
set(HEADERS
    src/core/AdcInterpolation.h
    src/core/DataFilter.h
    src/core/VacuumCalculator.h
    src/communication/SerialPortManager.h
    src/communication/Protocol.h
    src/ui/MainWindow.h
    src/ui/GaugeWidget.h
    src/ui/ChartWidget.h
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

# 链接 Qt5 库
target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt5::Core
    Qt5::Gui
    Qt5::Widgets
    Qt5::SerialPort
    Qt5::Charts
)

# 包含目录
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core
    ${CMAKE_CURRENT_SOURCE_DIR}/src/communication
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui
)

# 设置输出目录
set_target_properties(${PROJECT_NAME} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

