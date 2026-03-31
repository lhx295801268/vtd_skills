#ifndef TOOL_FINDER_H
#define TOOL_FINDER_H

#include <string>
#include <vector>
#include <sys/stat.h>

/**
 * @brief 工具查找器
 * 
 * 按照优先级查找工具：
 * 1. 本地工程目录: ./cpp_utils
 * 2. GitHub克隆: git@github.com:lhx295801268/cpp_utils.git
 * 3. 系统安装: /usr/bin, /usr/local/bin等
 */
class ToolFinder {
public:
    /**
     * @brief 查找可执行文件
     * @param toolName 工具名称
     * @return 工具路径，如果未找到返回空字符串
     */
    static std::string findExecutable(const std::string& toolName) {
        // 1. 本地工程目录
        std::string localPath = "./cpp_utils/bin/" + toolName;
        if (fileExists(localPath)) {
            return localPath;
        }
        
        // 2. 用户工程目录（上级目录）
        localPath = "../cpp_utils/bin/" + toolName;
        if (fileExists(localPath)) {
            return localPath;
        }
        
        // 3. 系统路径
        std::vector<std::string> systemPaths = {
            "/usr/bin/" + toolName,
            "/usr/local/bin/" + toolName,
            "/opt/" + toolName,
            "/opt/bin/" + toolName
        };
        
        for (const auto& path : systemPaths) {
            if (fileExists(path)) {
                return path;
            }
        }
        
        // 4. 使用which命令查找
        std::string whichCmd = "which " + toolName;
        FILE* pipe = popen(whichCmd.c_str(), "r");
        if (pipe) {
            char buffer[256];
            if (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
                pclose(pipe);
                std::string result = buffer;
                // 去除换行符
                result.erase(result.find_last_not_of("\n") + 1);
                if (!result.empty()) {
                    return result;
                }
            }
            pclose(pipe);
        }
        
        return "";  // 未找到
    }
    
    /**
     * @brief 查找库文件
     * @param libName 库名称（不含lib前缀和.so/.a后缀）
     * @return 库路径
     */
    static std::string findLibrary(const std::string& libName) {
        // 1. 本地工程目录
        std::vector<std::string> localPaths = {
            "./cpp_utils/lib/lib" + libName + ".so",
            "./cpp_utils/lib/lib" + libName + ".a",
            "../cpp_utils/lib/lib" + libName + ".so",
            "../cpp_utils/lib/lib" + libName + ".a"
        };
        
        for (const auto& path : localPaths) {
            if (fileExists(path)) {
                return path;
            }
        }
        
        // 2. 系统路径
        std::vector<std::string> systemPaths = {
            "/usr/lib/x86_64-linux-gnu/lib" + libName + ".so",
            "/usr/lib/lib" + libName + ".so",
            "/usr/local/lib/lib" + libName + ".so",
            "/opt/VTD/SDK/Lib/lib" + libName + ".so"
        };
        
        for (const auto& path : systemPaths) {
            if (fileExists(path)) {
                return path;
            }
        }
        
        return "";
    }
    
    /**
     * @brief 查找头文件目录
     * @param headerName 头文件名
     * @return 头文件目录
     */
    static std::string findInclude(const std::string& headerName) {
        // 1. 本地工程目录
        std::vector<std::string> localPaths = {
            "./cpp_utils/include",
            "../cpp_utils/include"
        };
        
        for (const auto& dir : localPaths) {
            std::string path = dir + "/" + headerName;
            if (fileExists(path)) {
                return dir;
            }
        }
        
        // 2. 系统路径
        std::vector<std::string> systemPaths = {
            "/usr/include",
            "/usr/local/include",
            "/opt/VTD/SDK/Include"
        };
        
        for (const auto& dir : systemPaths) {
            std::string path = dir + "/" + headerName;
            if (fileExists(path)) {
                return dir;
            }
        }
        
        return "";
    }
    
    /**
     * @brief 克隆GitHub仓库（如果本地不存在）
     * @param repoUrl Git仓库URL
     * @param targetDir 目标目录
     * @return 是否成功
     */
    static bool cloneIfNotExists(const std::string& repoUrl, const std::string& targetDir) {
        if (fileExists(targetDir)) {
            return true;  // 已存在
        }
        
        std::string cmd = "git clone " + repoUrl + " " + targetDir;
        int ret = system(cmd.c_str());
        
        return (ret == 0);
    }
    
private:
    static bool fileExists(const std::string& path) {
        struct stat buffer;
        return (stat(path.c_str(), &buffer) == 0);
    }
};

#endif // TOOL_FINDER_H
