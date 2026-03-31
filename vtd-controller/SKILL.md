# VTD Controller Skill

## 概述
VTD (Virtual Test Drive) 控制器，提供启动/停止控制、SCP协议处理、RDB数据接收、图像处理等功能。

## 环境
- **OS**: Ubuntu 20.04
- **Language**: C++

## 工具依赖

按优先级查找工具：
1. **本地工程目录**: `./cpp_utils` - 用户自行构建的工程目录
2. **GitHub**: `git@github.com:lhx295801268/cpp_utils.git` - 克隆到 `./cpp_utils`
3. **自我安装**: 通过apt、conda等安装系统依赖

### 依赖列表

| 工具 | 用途 | 安装方式 |
|------|------|----------|
| VTD API | VTD仿真接口 | 用户本地VTD安装 |
| spdlog | 日志输出 | cpp_utils或apt install libspdlog-dev |
| protobuf | 数据序列化 | cpp_utils或apt install libprotobuf-dev |
| ffmpeg | 视频合成 | apt install ffmpeg |
| boost | 线程/异步 | apt install libboost-all-dev |

## 使用方法

### 1. 准备阶段
```bash
# 克隆cpp_utils（如果本地没有）
git clone git@github.com:lhx295801268/cpp_utils.git ./cpp_utils
# 或使用用户自定义的工程目录
```

### 2. 编译
```bash
cd vtd-controller
mkdir build && cd build
cmake .. && make
```

### 3. 运行
```bash
./vtd_controller --start-script /path/to/start.sh --stop-script /path/to/stop.sh
```

## 配置说明

### Shell脚本路径
用户需要提供：
- `start_script`: 启动VTD的shell脚本路径
- `stop_script`: 停止VTD的shell脚本路径

### 端口配置
- **48190**: RDB主数据端口（默认）
- **48195**: RDB参与者数据端口（默认）
- **48192**: RDB图像/视频端口（可选）
- **SCP**: 仿真控制协议端口（默认48121）

### 视频输出
- `video_output_dir`: 视频输出目录
- `use_shm`: 是否使用共享内存模式
- `shm_key`: 共享内存key

## API说明

### VtdController类
```cpp
// 启动VTD（带重试和超时检测）
bool startVtd(int maxRetries = 10, int timeoutSec = 30);

// 停止VTD
bool stopVtd();

// 初始化SCP连接
bool initSCP(const string& hostname, int port = 48121);

// 初始化RDB连接  
bool initRDB(const string& hostname, int port = 48190);

// 设置外部SCP回调
void setExternalScpCallback(std::function<void(const string& cmd)> callback);

// 设置外部RDB回调
void setExternalRdbCallback(std::function<void(const RDB_MSG_t& msg)> callback);
```

### 外部回调使用示例
```cpp
// 设置SCP外部回调 - 响应外部控制命令
vtdController.setExternalScpCallback([](const string& cmd) {
    if (cmd == "getStatus") {
        // 返回VTD状态
    } else if (cmd == "getData") {
        // 返回VTD数据
    }
});

// 设置RDB外部回调 - 处理RDB数据
vtdController.setExternalRdbCallback([](const RDB_MSG_t& msg) {
    // 处理RDB消息
});
```

## 命令格式

### SCP控制命令
```xml
<!-- 停止仿真 -->
<SimCtrl><Stop/></SimCtrl>

<!-- 开始仿真 -->
<SimCtrl><Start/></SimCtrl>

<!-- 加载场景 -->
<SimCtrl><LoadScenario>path/to/scenario.xosc</LoadScenario></SimCtrl>

<!-- 加载道路 -->
<SimCtrl><LoadRoad>path/to/road.xodr</LoadRoad></SimCtrl>

<!-- 场景符号 -->
<Symbol name="scene_1_0">
```

### 外部请求格式
```xml
<!-- 请求VTD状态 -->
<ExtCtrl><GetStatus/></ExtCtrl>

<!-- 请求VTD数据 -->
<ExtCtrl><GetData><Frame/></GetData></ExtCtrl>
```

## 目录结构
```
vtd-controller/
├── SKILL.md
├── scripts/
│   ├── start_vtd.sh.sample    # 启动脚本示例
│   └── stop_vtd.sh.sample    # 停止脚本示例
├── include/
│   ├── vtd_controller.h      # 主控制器头文件
│   ├── scp_handler.h         # SCP处理
│   ├── rdb_handler.h         # RDB处理
│   └── image_processor.h     # 图像处理
├── src/
│   ├── vtd_controller.cpp
│   ├── scp_handler.cpp
│   ├── rdb_handler.cpp
│   ├── image_processor.cpp
│   └── CMakeLists.txt
└── example/
    └── main.cpp              # 使用示例
```
