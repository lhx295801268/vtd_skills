#ifndef RDB_HANDLER_H
#define RDB_HANDLER_H

#include <VtdApi/VtdApi.h>
#include <VtdToolkit/viRDBIcd.h>
#include <VtdToolkit/RDBHandler.hh>

#include <string>
#include <functional>
#include <queue>
#include <mutex>
#include <condition_variable>

using namespace VTD;

// 线程安全队列（简化版）
template<typename T>
class ThreadSafeQueue {
public:
    ThreadSafeQueue() = default;
    
    void push(const T& item) {
        std::lock_guard<std::mutex> lock(mutex_);
        queue_.push(item);
        cv_.notify_one();
    }
    
    bool pop(T& item, int timeoutMs = 10000) {
        std::unique_lock<std::mutex> lock(mutex_);
        if (cv_.wait_for(lock, std::chrono::milliseconds(timeoutMs), 
                        [this] { return !queue_.empty(); })) {
            item = queue_.front();
            queue_.pop();
            return true;
        }
        return false;
    }
    
    void clear() {
        std::lock_guard<std::mutex> lock(mutex_);
        while (!queue_.empty()) queue_.pop();
    }
    
    bool empty() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.empty();
    }
    
    size_t size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.size();
    }

private:
    std::queue<T> queue_;
    mutable std::mutex mutex_;
    std::condition_variable cv_;
};

// RDB数据结构（简化的参与者信息）
struct ParticipantInfo {
    uint32_t actorId;
    std::string actorName;
    double posX, posY, posZ;
    double roll, pitch, yaw;
    double velU, velV, velZ;
    double accU, accV, accZ;
    double length, width, height;
    uint32_t systemType;
    uint32_t actorType;
};

// 仿真数据
struct SimRdbInfo {
    uint32_t simulationFrame;
    uint32_t simulationTime;
    std::vector<ParticipantInfo> participants;
};

/**
 * @brief RDB处理器
 * 
 * 处理RDB（Run-Time Data Bus）消息
 * 支持多种数据类型的解析
 */
class RdbHandler {
public:
    using ExtCallback = std::function<void(const SimRdbInfo& data)>;
    using RawCallback = std::function<void(const RDB_MSG_t& msg)>;

    RdbHandler();
    ~RdbHandler();

    /**
     * @brief 初始化RDB连接
     * @param api VTD API实例
     * @param hostname 主机地址
     * @param port 端口
     * @param protocol 协议（udp/tcp）
     * @param maxTimeout 最大超时时间（秒）
     * @return 是否成功
     */
    bool init(VtdApi& api, const std::string& hostname, int port = 48190,
              const std::string& protocol = "udp", int maxTimeout = 30);

    /**
     * @brief 关闭连接
     */
    void close();

    /**
     * @brief 注册回调函数
     * @param connectionHandle 连接句柄
     * @param handler 处理函数
     */
    template<typename T>
    void registerCallback(ConnectionHandle connectionHandle,
                          T* obj,
                          void (T::*handler)(const ReceiveRDB*)) {
        if (api_ && connected_) {
            api_->registerEventFunc(obj, handler, connectionHandle);
        }
    }

    /**
     * @brief 设置外部回调（简化的参与者数据）
     * @param callback 回调函数
     */
    void setExtCallback(ExtCallback callback);

    /**
     * @brief 设置外部回调（原始RDB消息）
     * @param callback 回调函数
     */
    void setRawCallback(RawCallback callback);

    /**
     * @brief 处理接收到的RDB消息
     * @param msg RDB消息
     */
    void handleMessage(const ReceiveRDB* msg);

    /**
     * @brief 获取数据队列（用于48195端口）
     * @return 线程安全队列引用
     */
    ThreadSafeQueue<SimRdbInfo>& getDataQueue() { return dataQueue_; }

    // 状态获取
    uint32_t getSimFrame() const { return simFrame_; }
    uint32_t getSimTime() const { return simTime_; }
    bool isConnected() const { return connected_; }

    // 状态重置
    void reset();

private:
    // 解析RDB消息
    void parseRDBMessage(const RDB_MSG_t& msg);

    // 解析参与者数据
    ParticipantInfo parseParticipant(const RDB_OBJECT_STATE_t& obj);

    // 解析图像数据
    void parseImage(const RDB_MSG_t& msg);

    // 解析传感器数据
    void parseSensor(const RDB_MSG_t& msg);

    // 解析驱动控制数据
    void parseDriverCtrl(const RDB_MSG_t& msg);

    VtdApi* api_;
    ConnectionHandle connectionHandle_;
    bool connected_;

    // 仿真状态
    uint32_t simFrame_;
    uint32_t simTime_;

    // 数据队列（用于48195端口）
    ThreadSafeQueue<SimRdbInfo> dataQueue_;
    ThreadSafeQueue<std::string> imageQueue_;  // 48192图像队列

    // 外部回调
    ExtCallback extCallback_;
    RawCallback rawCallback_;
};

#endif // RDB_HANDLER_H
