/**
 * VTD Controller 使用示例
 * 
 * 演示如何使用VtdController:
 * 1. 启动/停止VTD
 * 2. 初始化SCP和RDB连接
 * 3. 设置外部回调处理SCP命令和RDB数据
 * 4. 视频录制功能
 */

#include "vtd_controller.h"
#include <iostream>
#include <memory>
#include <csignal>

// 全局控制器指针（用于信号处理）
std::unique_ptr<VtdController> g_vtdController;
bool g_running = true;

// 信号处理
void signalHandler(int signum) {
    std::cout << "\nReceived signal " << signum << ", shutting down..." << std::endl;
    g_running = false;
    
    if (g_vtdController) {
        g_vtdController->stopMainLoop();
        g_vtdController->stopVideoRecording();
    }
    
    exit(signum);
}

int main(int argc, char* argv[]) {
    // 注册信号处理
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
    
    std::cout << "=== VTD Controller Example ===" << std::endl;
    
    // ========== 配置参数 ==========
    std::string vtdHost = "127.0.0.1";        // VTD主机地址
    std::string startScript = "./start_vtd.sh";   // 启动脚本
    std::string stopScript = "./stop_vtd.sh";     // 停止脚本
    std::string videoOutputDir = "./output";      // 视频输出目录
    
    // 解析命令行参数（简化）
    if (argc > 1) startScript = argv[1];
    if (argc > 2) stopScript = argv[2];
    if (argc > 3) vtdHost = argv[3];
    
    // ========== 创建控制器 ==========
    g_vtdController = std::make_unique<VtdController>();
    
    // ========== 1. 启动VTD ==========
    std::cout << "\n[Step 1] Starting VTD..." << std::endl;
    if (!g_vtdController->startVtd(startScript, 5, 10)) {
        std::cerr << "Failed to start VTD" << std::endl;
        return 1;
    }
    std::cout << "VTD started" << std::endl;
    
    // ========== 2. 初始化SCP ==========
    std::cout << "\n[Step 2] Initializing SCP..." << std::endl;
    if (!g_vtdController->initSCP(vtdHost, 48121)) {
        std::cerr << "Failed to initialize SCP" << std::endl;
        return 1;
    }
    std::cout << "SCP initialized" << std::endl;
    
    // 设置外部SCP回调 - 处理外部控制命令
    g_vtdController->setExternalScpCallback([](const std::string& cmd) {
        std::cout << "[SCP External Callback] Received command: " << cmd << std::endl;
        
        if (cmd == "getStatus") {
            // TODO: 返回VTD状态
            std::cout << "  -> Responding with status" << std::endl;
        } else if (cmd == "getData:Frame") {
            // TODO: 返回帧数据
            std::cout << "  -> Responding with frame data" << std::endl;
        }
    });
    
    // ========== 3. 初始化RDB ==========
    std::cout << "\n[Step 3] Initializing RDB..." << std::endl;
    if (!g_vtdController->initRDB(vtdHost, 48190, "udp")) {
        std::cerr << "Failed to initialize RDB" << std::endl;
        return 1;
    }
    std::cout << "RDB initialized (port 48190)" << std::endl;
    
    // 初始化48195端口（参与者数据）
    if (!g_vtdController->initRDB_48195(vtdHost, 48195)) {
        std::cerr << "Failed to initialize RDB 48195" << std::endl;
    } else {
        std::cout << "RDB initialized (port 48195)" << std::endl;
    }
    
    // 初始化48192端口（图像数据）
    if (!g_vtdController->initRDB_48192(vtdHost, 48192)) {
        std::cerr << "Failed to initialize RDB 48192" << std::endl;
    } else {
        std::cout << "RDB initialized (port 48192)" << std::endl;
    }
    
    // 设置外部RDB回调 - 处理RDB数据
    g_vtdController->setExternalRdbCallback([](const RDB_MSG_t& msg) {
        // 处理原始RDB消息
        // 可以在这里解析各种数据类型
    });
    
    // ========== 4. 设置视频输出 ==========
    std::cout << "\n[Step 4] Setting up video output..." << std::endl;
    g_vtdController->setVideoOutputDir(videoOutputDir);
    g_vtdController->startVideoRecording();
    std::cout << "Video recording started" << std::endl;
    
    // ========== 5. 启动主循环 ==========
    std::cout << "\n[Step 5] Starting main loop..." << std::endl;
    g_vtdController->startMainLoop();  // 使用默认休眠时间
    
    std::cout << "\n=== VTD Controller Running ===" << std::endl;
    std::cout << "Press Ctrl+C to stop" << std::endl;
    
    // 主循环 - 等待事件
    while (g_running) {
        // 检查停止标志
        if (g_vtdController->hasReceivedStop()) {
            std::cout << "Received Stop command from SCP" << std::endl;
            break;
        }
        
        // 打印状态（每100帧）
        if (g_vtdController->getSimFrame() % 100 == 0 && g_vtdController->getSimFrame() > 0) {
            std::cout << "Frame: " << g_vtdController->getSimFrame() 
                      << ", Time: " << g_vtdController->getSimTime() << std::endl;
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    // ========== 6. 清理 ==========
    std::cout << "\n[Step 6] Cleaning up..." << std::endl;
    
    // 停止视频录制
    g_vtdController->stopVideoRecording();
    std::cout << "Video recording stopped" << std::endl;
    
    // 停止主循环
    g_vtdController->stopMainLoop();
    std::cout << "Main loop stopped" << std::endl;
    
    // 停止VTD
    g_vtdController->stopVtd(stopScript);
    std::cout << "VTD stopped" << std::endl;
    
    std::cout << "\n=== Example Completed ===" << std::endl;
    
    return 0;
}
