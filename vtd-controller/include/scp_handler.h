#ifndef SCP_HANDLER_H
#define SCP_HANDLER_H

#include <VtdApi/VtdApi.h>
#include <VtdToolkit/Scp/ScpBuilder.h>

#include <string>
#include <functional>
#include <vector>
#include <tuple>

using namespace VTD;

/**
 * @brief SCP处理器
 * 
 * 处理SCP（Simulation Control Protocol）消息
 * 支持的命令格式：
 * - <SimCtrl><Stop/></SimCtrl>
 * - <SimCtrl><Start/></SimCtrl>  
 * - <SimCtrl><LoadScenario>xxx.xosc</LoadScenario></SimCtrl>
 * - <SimCtrl><LoadRoad>xxx.xodr</LoadRoad></SimCtrl>
 * - <Symbol name="scene_xxx">
 */
class ScpHandler {
public:
    using ExtCallback = std::function<void(const std::string& cmd, std::string& response)>;

    ScpHandler();
    ~ScpHandler();

    /**
     * @brief 初始化SCP连接
     * @param api VTD API实例
     * @param hostname 主机地址
     * @param port 端口
     * @param maxTimeout 最大超时时间（秒）
     * @return 是否成功
     */
    bool init(VtdApi& api, const std::string& hostname, int port = 48121, int maxTimeout = 30);

    /**
     * @brief 关闭SCP连接
     */
    void close();

    /**
     * @brief 注册回调函数
     * @param handler 处理函数
     */
    template<typename T>
    void registerCallback(ConnectionHandle connectionHandle,
                          T* obj,
                          void (T::*handler)(const ReceiveSCP*)) {
        if (api_ && connected_) {
            api_->registerEventFunc(obj, handler, connectionHandle);
            api_->update();
        }
    }

    /**
     * @brief 设置外部回调（供外部使用）
     * @param callback 回调函数 (命令, 响应)
     */
    void setExtCallback(ExtCallback callback);

    /**
     * @brief 发送SCP命令
     * @param command 命令字符串
     * @return 是否成功
     */
    bool sendCommand(const std::string& command);

    /**
     * @brief 处理接收到的SCP消息
     * @param msg SCP消息
     */
    void handleMessage(const ReceiveSCP* msg);

    // 状态获取
    bool hasReceivedStop() const { return receivedStop_; }
    bool hasReceivedStart() const { return receivedStart_; }
    std::string getXoscPath() const { return xoscPath_; }
    std::string getXodrPath() const { return xodrPath_; }
    std::string getScpState() const { return scpState_; }
    std::vector<std::tuple<std::string, uint32_t, double>> getSegments() const { return segments_; }

    // 状态重置
    void reset();

private:
    // 解析命令
    std::string parseCommand(const std::string& message);

    VtdApi* api_;
    ConnectionHandle connectionHandle_;
    bool connected_;

    // 状态标志
    bool receivedStop_;
    bool receivedStart_;
    std::string scpState_;

    // 文件路径
    std::string xoscPath_;
    std::string xodrPath_;

    // 场景符号列表
    std::vector<std::tuple<std::string, uint32_t, double>> segments_;

    // 外部回调
    ExtCallback extCallback_;
};

#endif // SCP_HANDLER_H
