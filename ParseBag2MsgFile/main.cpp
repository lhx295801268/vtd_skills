/**
 * ParseBag2MsgFile
 * 解析ROS bag文件，提取topic信息并生成对应的.msg文件
 */

#include <ros/ros.h>
#include <rosbag/bag.h>
#include <rosbag/view.h>
#include <iostream>
#include <fstream>
#include <string>
#include <map>
#include <set>
#include <sstream>
#include <algorithm>
#include <sys/stat.h>

// 保存目录
std::string outputDir = "./msg_output";

// 创建目录
bool createDirectory(const std::string& path);

// 清理非法字符
std::string sanitizeName(const std::string& name);

// 简化类型名
std::string simplifyType(const std::string& fullType);

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cout << "Usage: " << argv[0] << " <bag_file> [output_dir]" << std::endl;
        std::cout << "Example: " << argv[0] << " data.bag ./msg_output" << std::endl;
        return 1;
    }

    std::string bagFile = argv[1];
    if (argc >= 3) {
        outputDir = argv[2];
    }

    // 创建输出目录
    if (!createDirectory(outputDir)) {
        std::cerr << "Failed to create output directory: " << outputDir << std::endl;
        return 1;
    }

    // 创建topic目录
    std::string topicsDir = outputDir + "/topics";
    createDirectory(topicsDir);

    try {
        // 打开bag文件
        rosbag::Bag bag;
        bag.open(bagFile, rosbag::bagmode::Read);

        // 获取所有topic信息
        std::map<std::string, std::set<std::string>> topicTypes;
        std::map<std::string, uint64_t> topicCounts;

        rosbag::View view(bag);
        for (const rosbag::MessageInstance& m : view) {
            std::string topic = m.getTopic();
            std::string datatype = m.getDataType();

            topicTypes[topic].insert(datatype);
            topicCounts[topic]++;
        }

        std::cout << "Found " << topicTypes.size() << " topics" << std::endl;

        // 生成topic列表文件
        std::ofstream topicListFile(topicsDir + "/topic_list.txt");
        topicListFile << "# Topic List" << std::endl;
        topicListFile << "# Format: topic_name message_type message_count" << std::endl;
        topicListFile << std::endl;

        // 生成每个topic的.msg文件
        for (const auto& pair : topicTypes) {
            const std::string& topic = pair.first;
            const std::set<std::string>& types = pair.second;

            std::cout << "Topic: " << topic << std::endl;

            for (const std::string& type : types) {
                std::cout << "  Type: " << type << std::endl;
                std::cout << "  Count: " << topicCounts[topic] << std::endl;

                // 生成文件名
                std::string topicName = sanitizeName(topic);
                std::string typeName = simplifyType(type);

                std::string msgFile = topicsDir + "/" + topicName + "_" + typeName + ".msg";

                // 生成.msg文件
                std::ofstream out(msgFile);
                out << "# Generated from ROS bag" << std::endl;
                out << "# Topic: " << topic << std::endl;
                out << "# Type: " << type << std::endl;
                out << "# Message count: " << topicCounts[topic] << std::endl;
                out << std::endl;

                // 尝试读取第一条消息来获取字段信息
                rosbag::View view2(bag, rosbag::TopicQuery(topic));
                for (const rosbag::MessageInstance& m : view2) {
                    if (m.getDataType() == type) {
                        // 获取消息描述
                        std::string md5 = m.getMD5Sum();
                        std::string msgDef = m.getMessageDefinition();

                        out << "# MD5: " << md5 << std::endl;
                        out << std::endl;

                        // 解析消息定义，提取字段
                        std::istringstream iss(msgDef);
                        std::string line;
                        while (std::getline(iss, line)) {
                            if (!line.empty() && line.find("MSG:") != 0) {
                                // 移除注释
                                std::string::size_type commentPos = line.find('#');
                                if (commentPos != std::string::npos) {
                                    line = line.substr(0, commentPos);
                                }

                                // 去除首尾空格
                                line.erase(0, line.find_first_not_of(" \t"));
                                line.erase(line.find_last_not_of(" \t") + 1);

                                if (!line.empty()) {
                                    out << line << std::endl;
                                }
                            }
                        }

                        break;  // 只读取第一条消息
                    }
                }

                out.close();

                // 写入topic列表
                topicListFile << topic << " " << type << " " << topicCounts[topic] << std::endl;

                std::cout << "  -> Generated: " << msgFile << std::endl;
            }
        }

        topicListFile.close();

        // 生成汇总文件
        std::ofstream summaryFile(outputDir + "/summary.txt");
        summaryFile << "ROS Bag Parse Summary" << std::endl;
        summaryFile << "=====================" << std::endl;
        summaryFile << "Bag file: " << bagFile << std::endl;
        summaryFile << "Output directory: " << outputDir << std::endl;
        summaryFile << "Total topics: " << topicTypes.size() << std::endl;
        summaryFile << std::endl;

        for (const auto& pair : topicTypes) {
            summaryFile << "Topic: " << pair.first << std::endl;
            for (const auto& type : pair.second) {
                summaryFile << "  Type: " << type << " (count: " << topicCounts[pair.first] << ")" << std::endl;
            }
        }
        summaryFile.close();

        bag.close();

        std::cout << std::endl << "Done! Output saved to: " << outputDir << std::endl;
        std::cout << "  - topics/topic_list.txt: Topic list" << std::endl;
        std::cout << "  - topics/*.msg: Message definitions" << std::endl;
        std::cout << "  - summary.txt: Summary" << std::endl;

    } catch (const rosbag::BagException& e) {
        std::cerr << "Bag error: " << e.what() << std::endl;
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}

bool createDirectory(const std::string& path) {
    struct stat st;
    if (stat(path.c_str(), &st) != 0) {
        return mkdir(path.c_str(), 0755) == 0;
    }
    return S_ISDIR(st.st_mode);
}

std::string sanitizeName(const std::string& name) {
    std::string result = name;
    std::replace(result.begin(), result.end(), '/', '_');
    std::replace(result.begin(), result.end(), ' ', '_');
    std::replace(result.begin(), result.end(), '-', '_');
    return result;
}

std::string simplifyType(const std::string& fullType) {
    std::string result = fullType;
    std::replace(result.begin(), result.end(), '/', '_');
    return result;
}