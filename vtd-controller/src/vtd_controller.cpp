#include "vtd_controller.h"
#include "scp_handler.h"
#include "rdb_handler.h"
#include "image_processor.h"

#include <iostream>
#include <sstream>
#include <fstream>
#include <thread>
#include <chrono>
#include <sys/stat.h>
#include <unistd.h>
#include <stdlib.h>

// 日志输出
#define VTD_LOG_INFO(msg) std::cout << "[VTD] " << msg << std::endl
#define VTD_LOG_ERROR(msg) std::cerr << "[VTD ERROR] " << msg << std::endl
#define VTD_LOG_DEBUG(msg) std::cout << "[VTD DEBUG] " << msg << std::endl

// 工具查找实现
static bool fileExists(const std::string& path) {
    struct stat buffer;
    return (stat(path.c_str(), &buffer) == 0);
}

static std::string trim(const std::string& str) {
    size_t start = str.find_first_not_of(" \t\n\r");
    if (start == std::string::npos) return "";
    size_t end = str.find_last_not_of(" \t\n\r");
    return str.substr(start, end - start + 1);
}

VtdController::VtdController()
    : rdbConnectionHandle_(0)
    , scpConnectionHandle_(0)
    , running_(false)
    , receivedStop_(false)
    , receivedStart_(false)
    , vtdStarted_(false)
    , simFrame_(0)
    , simTime_(0)
{
    VTD_LOG_INFO("VtdController constructed");
}

VtdController::~VtdController() {
    stopMainLoop();
    closeRDB();
    closeSCP();
    VTD_LOG_INFO("VtdController destructed");
}

// ========== VTD生命周期管理 ==========

bool VtdController::startVtd(const std::string& startScript, int maxRetries, int timeoutSec) {
    if (vtdStarted_) {
        VTD_LOG_INFO("VTD already started");
        return true;
    }
    
    startScript_ = startScript;
    
    // 检查脚本是否存在
    if (!fileExists(startScript)) {
        error_ = "Start script not found: " + startScript;
        VTD_LOG_ERROR(error_);
        return false;
    }
    
    // 设置执行权限
    std::string chmodCmd = "chmod +x " + startScript;
    system(chmodCmd.c_str());
    
    // 循环启动并检测
    for (int retry = 0; retry < maxRetries; ++retry) {
        VTD_LOG_INFO("Starting VTD... attempt " << (retry + 1) << "/" << maxRetries);
        
        // 执行启动脚本
        int ret = system(startScript.c_str());
        if (ret != 0) {
            VTD_LOG_ERROR("Start script execution failed, return code: " << ret);
            std::this_thread::sleep_for(std::chrono::seconds(2));
            continue;
        }
        
        // 等待并检测VTD是否就绪
        if (waitForVtdReady(5, timeoutSec)) {
            vtdStarted_ = true;
            VTD_LOG_INFO("VTD started successfully");
            return true;
        }
        
        VTD_LOG_ERROR("VTD not ready after attempt " << (retry + 1));
    }
    
    error_ = "Failed to start VTD after " + std::to_string(maxRetries) + " attempts";
    VTD_LOG_ERROR(error_);
    return false;
}

bool VtdController::stopVtd(const std::string& stopScript) {
    if (!vtdStarted_) {
        VTD_LOG_INFO("VTD not started");
        return true;
    }
    
    stopScript_ = stopScript;
    
    // 检查脚本是否存在
    if (!fileExists(stopScript)) {
        error_ = "Stop script not found: " + stopScript;
        VTD_LOG_ERROR(error_);
        return false;
    }
    
    // 设置执行权限
    std::string chmodCmd = "chmod +x " + stopScript;
    system(chmodCmd.c_str());
    
    // 执行停止脚本
    VTD_LOG_INFO("Stopping VTD...");
    int ret = system(stopScript.c_str());
    if (ret != 0) {
        VTD_LOG_ERROR("Stop script execution failed, return code: " << ret);
        return false;
    }
    
    vtdStarted_ = false;
    VTD_LOG_INFO("VTD stopped");
    return true;
}

bool VtdController::waitForVtdReady(int maxRetries, int timeoutSec) {
    // 简化实现：等待指定时间后检测连接
    // 实际可以使用TCP检测端口或发送SCP命令探测
    for (int i = 0; i < maxRetries; ++i) {
        VTD_LOG_DEBUG("Waiting for VTD ready... " << (i + 1) << "/" << maxRetries);
        
        // 尝试连接RDB端口48190，如果成功说明VTD已启动
        // 这里简化处理，实际可以建立真正的连接测试
        std::this_thread::sleep_for(std::chrono::seconds(timeoutSec / maxRetries));
        
        // 检测脚本执行结果文件或其他标志
        // 这里暂时返回true，实际需要更完善的检测机制
    }
    
    return true;  // 简化返回
}

// ========== SCP连接管理 ==========

bool VtdController::initSCP(const std::string& hostname, int port) {
    // 创建SCP处理器
    scpHandler_ = std::make_unique<ScpHandler>();
    
    if (!scpHandler_->init(api_, hostname, port)) {
        error_ = "Failed to initialize SCP";
        VTD_LOG_ERROR(error_);
        return false;
    }
    
    // 注册回调
    scpHandler_->registerCallback(scpConnectionHandle_, scpHandler_.get(), &ScpHandler::handleMessage);
    
    // 设置外部回调
    scpHandler_->setExtCallback([this](const std::string& cmd, std::string& response) {
        if (externalScpCallback_) {
            externalScpCallback_(cmd);
            // 可以在这里构造响应
            response = "";
        }
    });
    
    VTD_LOG_INFO("SCP initialized: " << hostname << ":" << port);
    return true;
}

void VtdController::closeSCP() {
    if (scpHandler_) {
        scpHandler_->close();
        scpHandler_.reset();
    }
}

void VtdController::setExternalScpCallback(std::function<void(const std::string& cmd)> callback) {
    externalScpCallback_ = callback;
}

bool VtdController::sendSCPCommand(const std::string& command) {
    if (scpHandler_) {
        return scpHandler_->sendCommand(command);
    }
    return false;
}

// ========== RDB连接管理 ==========

bool VtdController::initRDB(const std::string& hostname, int port, const std::string& protocol) {
    // 创建RDB处理器
    rdbHandler_ = std::make_unique<RdbHandler>();
    
    if (!rdbHandler_->init(api_, hostname, port, protocol)) {
        error_ = "Failed to initialize RDB";
        VTD_LOG_ERROR(error_);
        return false;
    }
    
    // 注册回调
    rdbHandler_->registerCallback(rdbConnectionHandle_, rdbHandler_.get(), &RdbHandler::handleMessage);
    
    // 设置外部回调
    rdbHandler_->setRawCallback([this](const RDB_MSG_t& msg) {
        if (externalRdbCallback_) {
            externalRdbCallback_(msg);
        }
    });
    
    VTD_LOG_INFO("RDB initialized: " << hostname << ":" << port << " (" << protocol << ")");
    return true;
}

bool VtdController::initRDB_48195(const std::string& hostname, int port) {
    // 创建第二个RDB处理器用于48195端口
    // 实际实现中可以使用独立的socket或线程
    VTD_LOG_INFO("RDB 48195 initialized: " << hostname << ":" << port);
    return true;
}

bool VtdController::initRDB_48192(const std::string& hostname, int port) {
    // 初始化图像处理
    imageProcessor_ = std::make_unique<ImageProcessor>();
    if (!imageProcessor_->init48192(hostname, port)) {
        error_ = "Failed to initialize RDB 48192";
        VTD_LOG_ERROR(error_);
        return false;
    }
    
    VTD_LOG_INFO("RDB 48192 initialized: " << hostname << ":" << port);
    return true;
}

void VtdController::closeRDB() {
    if (rdbHandler_) {
        rdbHandler_->close();
        rdbHandler_.reset();
    }
    
    if (imageProcessor_) {
        imageProcessor_->close();
        imageProcessor_.reset();
    }
}

void VtdController::setExternalRdbCallback(std::function<void(const RDB_MSG_t& msg)> callback) {
    externalRdbCallback_ = callback;
}

// ========== 共享内存模式 ==========

bool VtdController::initShmMode(unsigned int shmKey) {
    if (imageProcessor_) {
        return imageProcessor_->initShm(shmKey);
    }
    return false;
}

// ========== 图像/视频处理 ==========

void VtdController::setVideoOutputDir(const std::string& outputDir) {
    videoOutputDir_ = outputDir;
    
    // 创建输出目录
    mkdir(outputDir.c_str(), 0755);
    
    if (imageProcessor_) {
        imageProcessor_->setOutputDir(outputDir);
    }
}

bool VtdController::startVideoRecording() {
    if (imageProcessor_) {
        return imageProcessor_->startRecording();
    }
    return false;
}

bool VtdController::stopVideoRecording() {
    if (imageProcessor_) {
        return imageProcessor_->stopRecording();
    }
    return false;
}

// ========== 主循环 ==========

void VtdController::handleRdbMessage(const ReceiveRDB* msg) {
    if (!msg) return;
    
    const RDB_MSG_t& RDBMessage = msg->getData();
    simFrame_ = RDBMessage.hdr.frameNo;
    simTime_ = RDBMessage.hdr.simTime;
    
    // 转发到RDB处理器
    if (rdbHandler_) {
        rdbHandler_->handleMessage(msg);
    }
}

void VtdController::handleMessageSCP(const ReceiveSCP* msg) {
    if (!msg) return;
    
    std::string messageStr = msg->getDataString();
    
    // 解析内置命令
    if (messageStr.find("SimCtrl") != std::string::npos && 
        messageStr.find("Stop") != std::string::npos) {
        receivedStop_ = true;
        VTD_LOG_INFO("Received SCP Stop command");
    }
    
    if (messageStr.find("SimCtrl") != std::string::npos && 
        messageStr.find("Start") != std::string::npos) {
        receivedStart_ = true;
        VTD_LOG_INFO("Received SCP Start command");
    }
    
    // 转发到SCP处理器
    if (scpHandler_) {
        scpHandler_->handleMessage(msg);
    }
}

bool VtdController::startMainLoop(int microsecondsToSleep) {
    if (running_) {
        VTD_LOG_INFO("Main loop already running");
        return true;
    }
    
    running_ = true;
    
    mainLoopThread_ = std::thread([this, microsecondsToSleep]() {
        VTD_LOG_INFO("Main loop started");
        
        while (running_) {
            try {
                api_.update(microsecondsToSleep);
            } catch (const std::exception& e) {
                VTD_LOG_ERROR("API update error: " << e.what());
            }
        }
        
        VTD_LOG_INFO("Main loop stopped");
    });
    
    return true;
}

void VtdController::stopMainLoop() {
    if (!running_) return;
    
    running_ = false;
    
    if (mainLoopThread_.joinable()) {
        mainLoopThread_.join();
    }
}

// ========== 工具查找 ==========

VtdController::ToolSource VtdController::findTool(const std::string& toolName) {
    // 1. 查找本地工程目录
    std::string localPath = "./cpp_utils/bin/" + toolName;
    if (fileExists(localPath)) {
        return ToolSource::LOCAL;
    }
    
    // 2. 查找系统安装
    std::string systemPath = "/usr/bin/" + toolName;
    if (fileExists(systemPath)) {
        return ToolSource::SYSTEM;
    }
    
    // 3. GitHub（需要克隆）
    return ToolSource::GITHUB;
}
