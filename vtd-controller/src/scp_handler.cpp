#include "scp_handler.h"
#include <VtdCore/Timer.h>
#include <iostream>
#include <sstream>
#include <algorithm>
#include <cstring>
#include <fstream>

// 日志输出（简单实现，后续可替换为spdlog）
#define SCP_LOG_INFO(msg) std::cout << "[SCP] " << msg << std::endl
#define SCP_LOG_ERROR(msg) std::cerr << "[SCP ERROR] " << msg << std::endl

// 工具函数：字符串分割
static void splitString(const std::string& str, std::vector<std::string>& tokens, const std::string& delimiter) {
    size_t start = 0;
    size_t end = str.find(delimiter);
    while (end != std::string::npos) {
        tokens.push_back(str.substr(start, end - start));
        start = end + delimiter.length();
        end = str.find(delimiter, start);
    }
    tokens.push_back(str.substr(start));
}

ScpHandler::ScpHandler()
    : api_(nullptr)
    , connectionHandle_(0)
    , connected_(false)
    , receivedStop_(false)
    , receivedStart_(false)
    , scpState_("idle")
    , xoscPath_("")
    , xodrPath_("")
{
    segments_.clear();
}

ScpHandler::~ScpHandler() {
    close();
}

bool ScpHandler::init(VtdApi& api, const std::string& hostname, int port, int maxTimeout) {
    api_ = &api;
    
    Timer timer;
    timer.start();
    
    // 循环检测连接
    while (connectionHandle_ == 0 && timer.elapsedSeconds() < maxTimeout) {
        connectionHandle_ = api_->connectSCP(hostname, port);
        if (connectionHandle_ == 0) {
            std::this_thread::sleep_for(std::chrono::seconds(2));
        }
    }
    timer.stop();
    
    if (connectionHandle_) {
        connected_ = true;
        SCP_LOG_INFO("SCP connected to " << hostname << ":" << port);
        return true;
    }
    
    SCP_LOG_ERROR("Failed to connect SCP");
    return false;
}

void ScpHandler::close() {
    if (connected_ && api_ && connectionHandle_) {
        api_->deregisterEventFunc<ScpHandler, ReceiveSCP>(this, &ScpHandler::handleMessage, connectionHandle_);
        api_->disconnectSCP(connectionHandle_);
        connectionHandle_ = 0;
        connected_ = false;
        SCP_LOG_INFO("SCP disconnected");
    }
}

void ScpHandler::setExtCallback(ExtCallback callback) {
    extCallback_ = callback;
}

bool ScpHandler::sendCommand(const std::string& command) {
    if (!connected_ || !api_) {
        SCP_LOG_ERROR("SCP not connected");
        return false;
    }
    
    try {
        api_->sendScpCommand(command);
        SCP_LOG_INFO("Sent SCP command: " << command);
        return true;
    } catch (const std::exception& e) {
        SCP_LOG_ERROR("Failed to send SCP command: " << e.what());
        return false;
    }
}

void ScpHandler::handleMessage(const ReceiveSCP* msg) {
    if (!msg) return;
    
    std::string messageStr = msg->getDataString();
    
    // 记录原始消息
    static std::ofstream fs("scp.txt");
    if (fs.is_open()) {
        fs << messageStr << std::endl;
    }
    
    // ========== 内置SCP命令处理 ==========
    
    // 检查停止命令 <SimCtrl><Stop/></SimCtrl>
    if (messageStr.find("SimCtrl") != std::string::npos && 
        messageStr.find("Stop") != std::string::npos) {
        SCP_LOG_INFO("SCP Message found: <SimCtrl><Stop/></SimCtrl>");
        scpState_ = "stop";
        receivedStop_ = true;
    }
    
    // 检查开始命令 <SimCtrl><Start/></SimCtrl>
    if (messageStr.find("SimCtrl") != std::string::npos && 
        messageStr.find("Start") != std::string::npos) {
        SCP_LOG_INFO("SCP Message found: <SimCtrl><Start/></SimCtrl>");
        receivedStart_ = true;
    }
    
    // 检查加载场景命令 <SimCtrl><LoadScenario>xxx.xosc</LoadScenario></SimCtrl>
    if (messageStr.find("SimCtrl") != std::string::npos && 
        messageStr.find("LoadScenario") != std::string::npos) {
        std::vector<std::string> strs;
        splitString(messageStr, strs, "\"");
        if (strs.size() >= 2) {
            xoscPath_ = strs[1];
            SCP_LOG_INFO("scp find LoadScenario file: " << xoscPath_);
        }
    }
    
    // 检查加载道路命令 <SimCtrl><LoadRoad>xxx.xodr</LoadRoad></SimCtrl>
    if (messageStr.find("SimCtrl") != std::string::npos && 
        messageStr.find(".xodr") != std::string::npos) {
        std::vector<std::string> strs;
        splitString(messageStr, strs, "\"");
        if (strs.size() >= 2) {
            xodrPath_ = strs[1];
            SCP_LOG_INFO("scp find xodr file: " << xodrPath_);
        }
    }
    
    // 处理场景符号消息 <Symbol name="scene_xxx">
    if (messageStr.find("Symbol") != std::string::npos && 
        messageStr.find("scene") != std::string::npos) {
        std::vector<std::string> strs;
        splitString(messageStr, strs, "\"");
        if (strs.size() >= 2) {
            std::cout << strs[1] << std::endl;
            // 格式: scene_1_0 -> 提取名称、时间戳等
            segments_.emplace_back(std::make_tuple(strs[1].substr(6), 0, 0.0));
        }
    }
    
    // ========== 外部回调处理 ==========
    if (extCallback_) {
        // 检查是否是外部控制命令（ExtCtrl开头）
        if (messageStr.find("ExtCtrl") != std::string::npos) {
            std::string cmd = parseCommand(messageStr);
            std::string response;
            extCallback_(cmd, response);
            
            // 如果有响应，发送SCP回复
            if (!response.empty()) {
                sendCommand(response);
            }
        }
    }
}

std::string ScpHandler::parseCommand(const std::string& message) {
    // 解析外部控制命令
    // 格式: <ExtCtrl><GetStatus/></ExtCtrl> 或 <ExtCtrl><GetData><Frame/></GetData></ExtCtrl>
    std::string cmd;
    
    if (message.find("GetStatus") != std::string::npos) {
        cmd = "getStatus";
    } else if (message.find("GetData") != std::string::npos) {
        if (message.find("Frame") != std::string::npos) {
            cmd = "getData:Frame";
        } else if (message.find("Participant") != std::string::npos) {
            cmd = "getData:Participant";
        } else {
            cmd = "getData";
        }
    } else if (message.find("SetSpeed") != std::string::npos) {
        cmd = "setSpeed";
    }
    
    return cmd;
}

void ScpHandler::reset() {
    receivedStop_ = false;
    receivedStart_ = false;
    scpState_ = "idle";
    xoscPath_.clear();
    xodrPath_.clear();
    segments_.clear();
}
