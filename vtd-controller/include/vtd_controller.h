#ifndef VTD_CONTROLLER_H
#define VTD_CONTROLLER_H

#include <VtdApi/VtdApi.h>
#include <VtdToolkit/viRDBIcd.h>
#include <VtdToolkit/RDBHandler.hh>
#include <VtdNetwork/message.h>

using namespace VTD;

#include <string>
#include <functional>
#include <memory>
#include <thread>
#include <mutex>
#include <queue>
#include <condition_variable>

// 前向声明
class ScpHandler;
class RdbHandler;
class ImageProcessor;

/**
 * @brief VTD控制器类
 *
 * 管理VTD的启动/停止、SCP连接、RDB连接、图像处理等功能
 */
class VtdController {
public:
    // 工具查找优先级
    enum class ToolSource {
        LOCAL,      // 本地工程目录 ./cpp_utils
        GITHUB,     // GitHub克隆
        SYSTEM      // 系统安装
    };

    VtdController();
    ~VtdController();

    // ========== VTD生命周期管理 ==========
    
    /**
     * @brief 启动VTD
     * @param startScript 启动脚本路径
     * @param maxRetries 最大重试次数
     * @param timeoutSec 超时时间（秒）
     * @return 是否成功
     */
    bool startVtd(const std::string& startScript, 
                  int maxRetries = 10, 
                  int timeoutSec = 30);

    /**
     * @brief 停止VTD
     * @param stopScript 停止脚本路径
     * @return 是否成功
     */
    bool stopVtd(const std::string& stopScript);

    /**
     * @brief 等待VTD就绪（循环检测）
     * @param maxRetries 最大重试次数
     * @param timeoutSec 单次超时时间（秒）
     * @return 是否成功
     */
    bool waitForVtdReady(int maxRetries = 10, int timeoutSec = 30);

    // ========== SCP连接管理 ==========

    /**
     * @brief 初始化SCP连接
     * @param hostname VTD主机地址
     * @param port SCP端口（默认48121）
     * @return 是否成功
     */
    bool initSCP(const std::string& hostname, int port = 48121);

    /**
     * @brief 关闭SCP连接
     */
    void closeSCP();

    /**
     * @brief 设置外部SCP回调
     * @param callback 回调函数，参数为命令字符串
     */
    void setExternalScpCallback(std::function<void(const std::string& cmd)> callback);

    /**
     * @brief 发送SCP命令
     * @param command 命令字符串
     * @return 是否成功
     */
    bool sendSCPCommand(const std::string& command);

    // ========== RDB连接管理 ==========

    /**
     * @brief 初始化RDB连接
     * @param hostname VTD主机地址
     * @param port RDB端口（默认48190）
     * @param protocol 协议类型（udp/tcp）
     * @return 是否成功
     */
    bool initRDB(const std::string& hostname, int port = 48190, 
                 const std::string& protocol = "udp");

    /**
     * @brief 初始化RDB 48195端口（参与者数据）
     * @param hostname VTD主机地址
     * @param port 端口（默认48195）
     * @return 是否成功
     */
    bool initRDB_48195(const std::string& hostname, int port = 48195);

    /**
     * @brief 初始化RDB 48192端口（图像数据）
     * @param hostname VTD主机地址
     * @param port 端口（默认48192）
     * @return 是否成功
     */
    bool initRDB_48192(const std::string& hostname, int port = 48192);

    /**
     * @brief 关闭RDB连接
     */
    void closeRDB();

    /**
     * @brief 设置外部RDB回调
     * @param callback 回调函数，参数为RDB消息
     */
    void setExternalRdbCallback(std::function<void(const RDB_MSG_t& msg)> callback);

    // ========== 共享内存模式 ==========

    /**
     * @brief 初始化共享内存模式
     * @param shmKey 共享内存key
     * @return 是否成功
     */
    bool initShmMode(unsigned int shmKey);

    // ========== 图像/视频处理 ==========

    /**
     * @brief 设置视频输出目录
     * @param outputDir 输出目录
     */
    void setVideoOutputDir(const std::string& outputDir);

    /**
     * @brief 开始视频录制
     * @return 是否成功
     */
    bool startVideoRecording();

    /**
     * @brief 停止视频录制
     * @return 是否成功
     */
    bool stopVideoRecording();

    // ========== 主循环 ==========

    /**
     * @brief 启动主循环
     * @param microsecondsToSleep 每次循环休眠时间（微秒）
     * @return 是否成功
     */
    bool startMainLoop(int microsecondsToSleep = -1);

    /**
     * @brief 停止主循环
     */
    void stopMainLoop();

    /**
     * @brief 是否正在运行
     */
    bool isRunning() const { return running_; }

    // ========== 状态获取 ==========

    /**
     * @brief 获取仿真帧号
     */
    uint32_t getSimFrame() const { return simFrame_; }

    /**
     * @brief 获取仿真时间
     */
    uint32_t getSimTime() const { return simTime_; }

    /**
     * @brief 获取错误信息
     */
    std::string getError() const { return error_; }

    /**
     * @brief 是否收到停止命令
     */
    bool hasReceivedStop() const { return receivedStop_; }

    /**
     * @brief 是否收到开始命令
     */
    bool hasReceivedStart() const { return receivedStart_; }

private:
    // 内部处理函数
    void handleRdbMessage(const ReceiveRDB* msg);
    void handleMessageSCP(const ReceiveSCP* msg);

    // 工具查找
    ToolSource findTool(const std::string& toolName);

    // VTD API
    VtdApi api_;
    ConnectionHandle rdbConnectionHandle_;
    ConnectionHandle scpConnectionHandle_;

    // 状态标志
    bool running_;
    bool receivedStop_;
    bool receivedStart_;
    bool vtdStarted_;

    // 仿真状态
    uint32_t simFrame_;
    uint32_t simTime_;

    // 错误信息
    std::string error_;

    // 子处理器
    std::unique_ptr<ScpHandler> scpHandler_;
    std::unique_ptr<RdbHandler> rdbHandler_;
    std::unique_ptr<ImageProcessor> imageProcessor_;

    // 外部回调
    std::function<void(const std::string& cmd)> externalScpCallback_;
    std::function<void(const RDB_MSG_t& msg)> externalRdbCallback_;

    // 线程
    std::thread mainLoopThread_;
    std::mutex mtx_;

    // 配置文件路径
    std::string startScript_;
    std::string stopScript_;
    std::string videoOutputDir_;
};

#endif // VTD_CONTROLLER_H
