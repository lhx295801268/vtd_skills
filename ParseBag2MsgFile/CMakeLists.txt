cmake_minimum_required(VERSION 3.10)
project(ParseBag2MsgFile VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall")

# 查找ROS库
set(ROS_LIB_DIR "/opt/ros/noetic/lib")

# 包含目录
include_directories(
    /opt/ros/noetic/include
)

# 可执行程序
add_executable(parse_bag2msg main.cpp)

# 链接所有ROS依赖
target_link_libraries(parse_bag2msg
    ${ROS_LIB_DIR}/librosbag.so
    ${ROS_LIB_DIR}/librosbag_storage.so
    ${ROS_LIB_DIR}/librostime.so
    ${ROS_LIB_DIR}/libroscpp.so
    ${ROS_LIB_DIR}/librosconsole.so
    ${ROS_LIB_DIR}/libroscpp_serialization.so
    ${ROS_LIB_DIR}/libxmlrpcpp.so
    ${ROS_LIB_DIR}/libcpp_common.so
    ${ROS_LIB_DIR}/libroslib.so
    ${ROS_LIB_DIR}/libroslz4.so
    ${ROS_LIB_DIR}/libclass_loader.so
    pthread
    dl
)

# 安装
install(TARGETS parse_bag2msg
    RUNTIME DESTINATION bin)