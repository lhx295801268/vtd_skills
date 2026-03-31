cmake_minimum_required(VERSION 3.10)
project(VtdController VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -g")

# 本地VTD目录
set(LOCAL_VTD_DIR "${CMAKE_SOURCE_DIR}/../../vtd" CACHE PATH "本地VTD目录")

# VTD库目录
set(VTD_LIB_DIR "${LOCAL_VTD_DIR}/lib" CACHE PATH "VTD库目录")
set(VTD_INCLUDE_DIR "${LOCAL_VTD_DIR}/include" CACHE PATH "VTD头文件目录")

# 包含目录
include_directories(
    ${CMAKE_SOURCE_DIR}/../include
    ${VTD_INCLUDE_DIR}
)

# 源文件
set(SOURCES
    vtd_controller.cpp
    scp_handler.cpp
    rdb_handler.cpp
    image_processor.cpp
)

# 创建静态库
add_library(vtd_controller STATIC ${SOURCES})

# 示例程序 - 注释掉因为链接boost版本不匹配
# add_executable(vtd_example
#     ${CMAKE_SOURCE_DIR}/../example/main.cpp)
# target_link_libraries(vtd_example
#     vtd_controller
#     pthread dl
#     boost_system boost_thread boost_chrono
#     ${VTD_LIB_DIR}/libVtdToolkit.a
#     ${VTD_LIB_DIR}/libVtdApiCore.a
#     ${VTD_LIB_DIR}/libVtdCore.a
#     ${VTD_LIB_DIR}/libVtdNetwork.a
#     ${VTD_LIB_DIR}/libVtdThreads.a
#     ${VTD_LIB_DIR}/libVtdCompression.a
#     ${VTD_LIB_DIR}/libVtdMath.a
# )

# 安装
install(TARGETS vtd_controller
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib)

install(DIRECTORY ${CMAKE_SOURCE_DIR}/include/
    DESTINATION include/vtd_controller)