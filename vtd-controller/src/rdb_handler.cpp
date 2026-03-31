#include "rdb_handler.h"
#include <VtdCore/Timer.h>
#include <iostream>
#include <cstring>
#include <fstream>

// 日志输出
#define RDB_LOG_INFO(msg) std::cout << "[RDB] " << msg << std::endl
#define RDB_LOG_ERROR(msg) std::cerr << "[RDB ERROR] " << msg << std::endl
#define RDB_LOG_DEBUG(msg) std::cout << "[RDB DEBUG] " << msg << std::endl

RdbHandler::RdbHandler()
    : api_(nullptr)
    , connectionHandle_(0)
    , connected_(false)
    , simFrame_(0)
    , simTime_(0)
{
}

RdbHandler::~RdbHandler() {
    close();
}

bool RdbHandler::init(VtdApi& api, const std::string& hostname, int port,
                      const std::string& protocol, int maxTimeout) {
    api_ = &api;

    // 确定协议类型
    Protocols::Enum rdbProtocol;
    if (protocol == "tcp") {
        rdbProtocol = Protocols::Protocols::RDB_TCP;
    } else {
        rdbProtocol = Protocols::Protocols::RDB_UDP;
    }

    Timer timer;
    timer.start();

    // 循环检测连接
    while (connectionHandle_ == 0 && timer.elapsedSeconds() < maxTimeout) {
        connectionHandle_ = api_->connectRDB(hostname, port, rdbProtocol);
        if (connectionHandle_ == 0) {
            std::this_thread::sleep_for(std::chrono::seconds(2));
        }
    }
    timer.stop();

    if (connectionHandle_) {
        connected_ = true;
        RDB_LOG_INFO("RDB connected to " << hostname << ":" << port << " (" << protocol << ")");
        return true;
    }

    RDB_LOG_ERROR("Failed to connect RDB");
    return false;
}

void RdbHandler::close() {
    if (connected_ && api_ && connectionHandle_) {
        api_->deregisterEventFunc(this, &RdbHandler::handleMessage, connectionHandle_);
        api_->disconnectRDB(connectionHandle_);
        connectionHandle_ = 0;
        connected_ = false;
        RDB_LOG_INFO("RDB disconnected");
    }
}

void RdbHandler::setExtCallback(ExtCallback callback) {
    extCallback_ = callback;
}

void RdbHandler::setRawCallback(RawCallback callback) {
    rawCallback_ = callback;
}

void RdbHandler::handleMessage(const ReceiveRDB* msg) {
    if (!msg) return;

    const RDB_MSG_t& RDBMessage = msg->getData();

    // 更新仿真状态
    simFrame_ = RDBMessage.hdr.frameNo;
    simTime_ = RDBMessage.hdr.simTime;

    // ========== 外部原始回调 ==========
    if (rawCallback_) {
        rawCallback_(RDBMessage);
    }

    // 解析RDB消息 - 简化版
    parseRDBMessage(RDBMessage);

    // ========== 外部简化回调 ==========
    if (extCallback_) {
        SimRdbInfo info;
        info.simulationFrame = simFrame_;
        info.simulationTime = simTime_;
        extCallback_(info);
    }
}

void RdbHandler::parseRDBMessage(const RDB_MSG_t& msg) {
    // 简化解析
    unsigned int noElements = 0;

    // 查找OBJECT_STATE
    Framework::RDBHandler::getFirstEntry(&msg, RDB_PKG_ID_OBJECT_STATE, noElements, false);

    if (noElements > 0) {
        RDB_LOG_DEBUG("RDB OBJECT_STATE: " << noElements << " elements");
    }

    // 查找IMAGE
    Framework::RDBHandler::getFirstEntry(&msg, RDB_PKG_ID_IMAGE, noElements, false);
    if (noElements > 0) {
        parseImage(msg);
    }

    // 查找DRIVER_CTRL
    Framework::RDBHandler::getFirstEntry(&msg, RDB_PKG_ID_DRIVER_CTRL, noElements, false);
    if (noElements > 0) {
        RDB_LOG_DEBUG("RDB DRIVER_CTRL: " << noElements << " elements");
    }
}

ParticipantInfo RdbHandler::parseParticipant(const RDB_OBJECT_STATE_t& obj) {
    ParticipantInfo info;

    info.actorId = obj.base.id;
    info.posX = obj.base.pos.x;
    info.posY = obj.base.pos.y;
    info.posZ = obj.base.pos.z;

    // 简化 - 其他字段需要从扩展数据获取
    info.roll = 0.0;
    info.pitch = 0.0;
    info.yaw = 0.0;
    info.velU = 0.0;
    info.velV = 0.0;
    info.velZ = 0.0;
    info.accU = 0.0;
    info.accV = 0.0;
    info.accZ = 0.0;
    info.length = 0.0;
    info.width = 0.0;
    info.height = 0.0;
    info.systemType = 0;
    info.actorType = obj.base.type;

    // 名称
    info.actorName = "Actor_" + std::to_string(obj.base.id);

    return info;
}

void RdbHandler::parseImage(const RDB_MSG_t& msg) {
    RDB_LOG_DEBUG("RDB IMAGE data received");
}

void RdbHandler::parseSensor(const RDB_MSG_t& msg) {
    RDB_LOG_DEBUG("RDB SENSOR data received");
}

void RdbHandler::parseDriverCtrl(const RDB_MSG_t& msg) {
    RDB_LOG_DEBUG("RDB DRIVER_CTRL data received");
}

void RdbHandler::reset() {
    simFrame_ = 0;
    simTime_ = 0;
    dataQueue_.clear();
    imageQueue_.clear();
}