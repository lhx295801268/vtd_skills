#include "image_processor.h"
#include <iostream>
#include <sstream>
#include <fstream>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <iomanip>
#include <ctime>

// 日志输出
#define IMG_LOG_INFO(msg) std::cout << "[IMG] " << msg << std::endl
#define IMG_LOG_ERROR(msg) std::cerr << "[IMG ERROR] " << msg << std::endl
#define IMG_LOG_DEBUG(msg) std::cout << "[IMG DEBUG] " << msg << std::endl

ImageProcessor::ImageProcessor()
    : running_(false)
    , recording_(false)
    , useShm_(false)
    , frameCount_(0)
{
    // 查找ffmpeg路径
    // 优先级：1. 本地cpp_utils 2. 系统安装
    std::string ffmpegLocal = "./cpp_utils/bin/ffmpeg";
    struct stat buffer;
    if (stat(ffmpegLocal.c_str(), &buffer) == 0) {
        ffmpegPath_ = ffmpegLocal;
    } else {
        ffmpegPath_ = "ffmpeg";  // 系统默认
    }
    
    IMG_LOG_INFO("ffmpeg path: " << ffmpegPath_);
}

ImageProcessor::~ImageProcessor() {
    stopRecording();
    close();
}

bool ImageProcessor::init48192(const std::string& hostname, int port) {
    // 这里需要建立socket连接接收48192数据
    // 简化实现，后续可结合VTD API或自定义socket
    IMG_LOG_INFO("Init 48192 socket: " << hostname << ":" << port);
    useShm_ = false;
    return true;
}

bool ImageProcessor::initShm(unsigned int shmKey) {
    // 这里需要实现共享内存读取
    // 使用VTD的SharedMemoryIO
    IMG_LOG_INFO("Init shared memory: key=" << shmKey);
    useShm_ = true;
    return true;
}

void ImageProcessor::setOutputDir(const std::string& outputDir) {
    outputDir_ = outputDir;
    
    // 创建临时目录用于保存帧
    tempDir_ = outputDir + "/temp_frames";
    mkdir(tempDir_.c_str(), 0755);
    
    IMG_LOG_INFO("Output directory: " << outputDir_);
    IMG_LOG_INFO("Temp directory: " << tempDir_);
}

bool ImageProcessor::startRecording() {
    if (recording_) {
        IMG_LOG_ERROR("Already recording");
        return false;
    }
    
    if (outputDir_.empty()) {
        IMG_LOG_ERROR("Output directory not set");
        return false;
    }
    
    // 创建临时目录
    mkdir(tempDir_.c_str(), 0755);

    // 生成视频文件名
    std::time_t now = std::time(nullptr);
    char timestr[32];
    std::strftime(timestr, sizeof(timestr), "%Y%m%d_%H%M%S", std::localtime(&now));
    videoPath_ = outputDir_ + "/video_" + std::string(timestr) + ".mp4";
    
    recording_ = true;
    frameCount_ = 0;
    
    // 启动处理线程
    running_ = true;
    processingThread_ = std::thread(&ImageProcessor::processingThread, this);
    
    IMG_LOG_INFO("Started recording: " << videoPath_);
    return true;
}

bool ImageProcessor::stopRecording() {
    if (!recording_) {
        return false;
    }
    
    recording_ = false;
    
    // 等待处理线程结束
    if (processingThread_.joinable()) {
        processingThread_.join();
    }
    
    // 生成视频
    if (frameCount_ > 0) {
        generateVideo();
    }
    
    // 清理临时文件
    cleanupTempFiles();
    
    IMG_LOG_INFO("Stopped recording. Total frames: " << frameCount_);
    return true;
}

void ImageProcessor::addFrame(const ImageFrame& frame) {
    if (!useShm_) {
        std::lock_guard<std::mutex> lock(mtx_);
        socketImageQueue_.push(frame);
        cv_.notify_one();
    }
}

void ImageProcessor::addShmFrame(const ImageFrame& frame) {
    if (useShm_) {
        std::lock_guard<std::mutex> lock(mtx_);
        shmImageQueue_.push(frame);
        cv_.notify_one();
    }
}

bool ImageProcessor::matchFrame(uint32_t frameNo) {
    std::lock_guard<std::mutex> lock(mtx_);
    
    // 检查socket队列
    std::queue<ImageFrame> tempSocket;
    bool found = false;
    while (!socketImageQueue_.empty()) {
        ImageFrame frame = socketImageQueue_.front();
        socketImageQueue_.pop();
        
        if (frame.frameNo == frameNo) {
            matchedFrames_.push(frame);
            found = true;
        } else {
            tempSocket.push(frame);
        }
    }
    socketImageQueue_ = tempSocket;
    
    // 检查共享内存队列
    std::queue<ImageFrame> tempShm;
    while (!shmImageQueue_.empty()) {
        ImageFrame frame = shmImageQueue_.front();
        shmImageQueue_.pop();
        
        if (frame.frameNo == frameNo) {
            if (found) {
                // 如果socket队列已找到，只保留一份
                matchedFrames_.push(frame);
            } else {
                matchedFrames_.push(frame);
                found = true;
            }
        } else {
            tempShm.push(frame);
        }
    }
    shmImageQueue_ = tempShm;
    
    return found;
}

void ImageProcessor::close() {
    running_ = false;
    cv_.notify_all();
    
    if (processingThread_.joinable()) {
        processingThread_.join();
    }
    
    // 清空队列
    while (!socketImageQueue_.empty()) socketImageQueue_.pop();
    while (!shmImageQueue_.empty()) shmImageQueue_.pop();
    while (!matchedFrames_.empty()) matchedFrames_.pop();
    
    IMG_LOG_INFO("ImageProcessor closed");
}

void ImageProcessor::processingThread() {
    while (running_) {
        ImageFrame frame;
        bool hasFrame = false;
        
        {
            std::unique_lock<std::mutex> lock(mtx_);
            cv_.wait_for(lock, std::chrono::milliseconds(100), [this] {
                return !socketImageQueue_.empty() || !shmImageQueue_.empty() || !running_;
            });
            
            if (!running_) break;
            
            // 优先处理socket队列
            if (!socketImageQueue_.empty()) {
                frame = socketImageQueue_.front();
                socketImageQueue_.pop();
                hasFrame = true;
            } else if (!shmImageQueue_.empty()) {
                frame = shmImageQueue_.front();
                shmImageQueue_.pop();
                hasFrame = true;
            }
        }
        
        if (hasFrame && recording_) {
            // 保存到临时文件
            char filename[256];
            snprintf(filename, sizeof(filename), "%s/frame_%06d.jpg", tempDir_.c_str(), frame.frameNo);
            saveImage(frame, filename);
            frameCount_++;
        }
    }
}

bool ImageProcessor::saveImage(const ImageFrame& frame, const std::string& filename) {
    std::ofstream fs(filename, std::ios::binary);
    if (!fs.is_open()) {
        IMG_LOG_ERROR("Failed to save image: " << filename);
        return false;
    }
    
    fs.write(reinterpret_cast<const char*>(frame.data.data()), frame.data.size());
    fs.close();
    
    IMG_LOG_DEBUG("Saved image: " << filename);
    return true;
}

bool ImageProcessor::generateVideo() {
    if (tempDir_.empty() || videoPath_.empty()) {
        IMG_LOG_ERROR("Temp dir or video path not set");
        return false;
    }
    
    // 使用ffmpeg合成视频
    // ffmpeg -framerate 30 -i frame_%06d.jpg -c:v libx264 -pix_fmt yuv420p output.mp4
    std::string cmd = ffmpegPath_ + 
        " -framerate 30 -i " + tempDir_ + "/frame_%06d.jpg " +
        "-c:v libx264 -pix_fmt yuv420p " + videoPath_;
    
    IMG_LOG_INFO("Generating video with command: " << cmd);
    
    int ret = system(cmd.c_str());
    if (ret == 0) {
        IMG_LOG_INFO("Video generated: " << videoPath_);
        return true;
    } else {
        IMG_LOG_ERROR("Failed to generate video, return code: " << ret);
        return false;
    }
}

void ImageProcessor::cleanupTempFiles() {
    // 清理临时帧文件
    if (!tempDir_.empty()) {
        std::string cmd = "rm -rf " + tempDir_;
        system(cmd.c_str());
        IMG_LOG_INFO("Cleaned up temp files: " << tempDir_);
    }
}
