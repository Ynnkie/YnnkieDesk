cmake_minimum_required(VERSION 3.16)    # 最低版本要求
project(YnnkieDesk VERSION 1.0.0 LANGUAGES CXX) # 项目名称 版本号 语言

set(CMAKE_AUTOUIC ON)   # 自动处理UI文件
set(CMAKE_AUTOMOC ON)   # 自动处理MOC文件
set(CMAKE_AUTORCC ON)   # 自动处理资源文件

set(CMAKE_CXX_STANDARD 17)  # 设置C++标准
set(CMAKE_CXX_STANDARD_REQUIRED ON) # 要求使用C++标准

find_package(Qt6 REQUIRED COMPONENTS Widgets Network)   # 查找Qt6模块

# 设置路径变量
set(EXE_PATH ${CMAKE_SOURCE_DIR}/bin)   # 可执行文件输出路径
set(LIB_PATH ${CMAKE_SOURCE_DIR}/bin)   # 库文件输出路径
set(PLUGIN_PATH ${CMAKE_SOURCE_DIR}/bin/plugin) # 插件输出根目录；各插件在其下使用独立子目录

set(EXECUTABLE_OUTPUT_PATH ${EXE_PATH}) # 设置可执行文件输出路径

# 添加子目录
add_subdirectory(main)
add_subdirectory(public)
add_subdirectory(test)
add_subdirectory(globalsearch)

qt_add_executable(${PROJECT_NAME})  # 创建可执行文件

# 链接库
target_link_libraries(${PROJECT_NAME} PRIVATE
    # QT
    Qt6::Widgets
    # 自定义
    main
    public
    test
    globalsearch
)

# 设置目标属性
set_target_properties(
    ${PROJECT_NAME} PROPERTIES
    WIN32_EXECUTABLE FALSE   # 设置为Windows应用程序
)