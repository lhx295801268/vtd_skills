#ifndef IMAGE_PROCESSOR_H
#define IMAGE_PROCESSOR_H

#include <string>
#include <functional>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <atomic>
#include <memory>

// 图像帧结构
struct ImageFrame {
    uint32_t frameNo;
    uint64_t timestamp;
    std::vector<uint8_t> data;
    std::string encoding;  // jpg, png, etc.
};

/**
 * @brief 图像处理器
 * 
 * 处理VTD的图像数据：
 * 1. 通过48192端口接收图像
 * 2. 通过共享内存读取图像
 * 3. 帧号匹配
 * 4. ffmpeg合成视频
 */
class ImageProcessor {
public:
    ImageProcessor();
    ~ImageProcessor();

    /**
     * @brief 初始化48192端口接收
     * @param hostname 主机地址
     * @param port 端口（默认48192）
     * @return 是否成功
     */
    bool init48192(const std::string& hostname, int port = 48192);

    /**
     * @brief 初始化共享内存模式
     * @param shmKey 共享内存key
     * @return 是否成功
     */
    bool initShm(unsigned int shmKey);

    /**
     * @brief 设置视频输出目录
     * @param outputDir 输出目录
     */
    void setOutputDir(const std::string& outputDir);

    /**
     * @brief 开始视频录制
     * @return 是否成功
     */
    bool startRecording();

    /**
     * @brief 停止视频录制
     * @return 是否成功
     */
    bool stopRecording();

    /**
     * @brief 添加图像到处理队列
     * @param frame 图像帧
     */
    void addFrame(const ImageFrame& frame);

    /**
     * @brief 从共享内存添加图像
     * @param frame 图像帧
     */
    void addShmFrame(const ImageFrame& frame);

    /**
     * @brief 帧号匹配检查
     * @param frameNo 帧号
     * @return 是否匹配
     */
    bool matchFrame(uint32_t frameNo);

    /**
     * @brief 关闭所有连接
     */
    void close();

    /**
     * @brief 是否正在录制
     */
    bool isRecording() const { return recording_; }

    /**
     * @brief 获取已处理的帧数
     */
    uint32_t getFrameCount() const { return frameCount_; }

private:
    // 图像处理线程
    void processingThread();

    // 保存图像到文件
    bool saveImage(const ImageFrame& frame, const std::string& filename);

    // 调用ffmpeg合成视频
    bool generateVideo();

    // 清理临时文件
    void cleanupTempFiles();

    // 内部变量
    bool running_;
    bool recording_;
    bool useShm_;

    // 图像队列
    std::queue<ImageFrame> socketImageQueue_;  // 48192队列
    std::queue<ImageFrame> shmImageQueue_;     // 共享内存队列

    // 匹配的帧队列（用于视频生成）
    std::queue<ImageFrame> matchedFrames_;

    // 线程和同步
    std::thread processingThread_;
    std::mutex mtx_;
    std::condition_variable cv_;
    std::atomic<uint32_t> frameCount_;

    // 配置
    std::string outputDir_;
    std::string tempDir_;
    std::string videoPath_;

    // ffmpeg路径（查找优先级：本地 > 系统）
    std::string ffmpegPath_;
};

#endif // IMAGE_PROCESSOR_H
