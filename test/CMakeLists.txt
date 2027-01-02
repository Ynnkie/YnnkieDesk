cmake_minimum_required(VERSION 3.16)    # CMake最小版本要求
project(test)   # 项目名称

set(LIBRARY_OUTPUT_PATH ${PLUGIN_PATH}/${PROJECT_NAME})   # 测试插件独立输出目录

include_directories(../public)  # 包含公共头文件目录

aux_source_directory(./ TEST_SRC)   # 添加源文件
add_library(${PROJECT_NAME} SHARED ${TEST_SRC}) # 创建库文件
target_compile_definitions(${PROJECT_NAME} PRIVATE LIBRARY)

# 链接库
target_link_libraries(${PROJECT_NAME} PRIVATE
    # QT6
    Qt6::Widgets
    # 自定义
    public
)
