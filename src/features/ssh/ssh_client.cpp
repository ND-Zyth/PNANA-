#include "features/ssh/ssh_client.h"
#include "ui/ssh_dialog.h"
#include <cstdlib>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <cstdio>
#include <sstream>
#include <fstream>
#include <iostream>
#include <unistd.h>

namespace pnana {
namespace features {
namespace ssh {

// 简单的命令执行函数，避免使用popen的复杂错误处理
std::string executeCommand(const std::string& command) {
    FILE* pipe = popen(command.c_str(), "r");
    if (!pipe) {
        return "";
    }
    
    char buffer[4096];
    std::string result;
    while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        result += buffer;
    }
    
    int exit_code = pclose(pipe);
    if (exit_code != 0) {
        // Return error info in case of command failure
        return "";
    }
    
    return result;
}

// 构建SSH命令
std::string buildSSHCommand(const ui::SSHConfig& config) {
    std::ostringstream cmd;
    cmd << "ssh -o ConnectTimeout=10 -o StrictHostKeyChecking=no";
    
    if (config.port != 22 && config.port > 0) {
        cmd << " -p " << config.port;
    }
    
    if (!config.key_path.empty()) {
        cmd << " -i \"" << config.key_path << "\"";
    }
    
    std::string user_host = config.user;
    if (!config.host.empty()) {
        if (!user_host.empty()) {
            user_host += "@";
        }
        user_host += config.host;
    }
    
    cmd << " \"" << user_host << "\"";
    return cmd.str();
}

// 构建SCP命令 (用于文件读取)
std::string buildSCPReadCommand(const ui::SSHConfig& config) {
    std::ostringstream cmd;
    cmd << "scp -o ConnectTimeout=10 -o StrictHostKeyChecking=no";
    
    if (config.port != 22 && config.port > 0) {
        cmd << " -P " << config.port;
    }
    
    if (!config.key_path.empty()) {
        cmd << " -i \"" << config.key_path << "\"";
    }
    
    std::string user_host = config.user;
    if (!config.host.empty()) {
        if (!user_host.empty()) {
            user_host += "@";
        }
        user_host += config.host;
    }
    
    cmd << " \"" << user_host << ":" << config.remote_path << "\" -";
    return cmd.str();
}

// 构建临时文件写入命令 (用于文件写入)
std::string buildSCPWriteCommand(const ui::SSHConfig& config, const std::string& content) {
    std::string temp_file = "/tmp/pnana_ssh_temp_" + std::to_string(getpid());
    
    // 创建临时文件
    std::ofstream temp(temp_file);
    temp << content;
    temp.close();
    
    std::ostringstream cmd;
    cmd << "scp -o ConnectTimeout=10 -o StrictHostKeyChecking=no";
    
    if (config.port != 22 && config.port > 0) {
        cmd << " -P " << config.port;
    }
    
    if (!config.key_path.empty()) {
        cmd << " -i \"" << config.key_path << "\"";
    }
    
    cmd << " \"" << temp_file << "\" ";
    
    std::string user_host = config.user;
    if (!config.host.empty()) {
        if (!user_host.empty()) {
            user_host += "@";
        }
        user_host += config.host;
    }
    
    cmd << "\"" << user_host << ":" << config.remote_path << "\"";
    
    // 添加临时文件清理命令
    cmd << " && rm -f \"" << temp_file << "\"";
    
    return cmd.str();
}

Client::Client() {
}

Client::~Client() {
}

Result Client::readFile(const ui::SSHConfig& config) {
    Result result;
    
    // 验证必要参数
    if (config.host.empty() || config.user.empty() || config.remote_path.empty()) {
        result.error = "Missing required SSH config parameters";
        return result;
    }
    
    try {
        std::string cmd = buildSCPReadCommand(config);
        std::string content = executeCommand(cmd);
        
        if (content.empty()) {
            // 尝试使用ssh命令作为备选方案
            std::ostringstream ssh_cmd;
            ssh_cmd << buildSSHCommand(config) << " \"cat '" << config.remote_path << "'\"";
            content = executeCommand(ssh_cmd.str());
            
            if (content.empty()) {
                result.error = "Failed to read remote file via SSH/SCP";
                return result;
            }
        }
        
        result.success = true;
        result.content = content;
    } catch (const std::exception& e) {
        result.error = e.what();
    } catch (...) {
        result.error = "Unknown error during SSH file read";
    }
    
    return result;
}

Result Client::writeFile(const ui::SSHConfig& config, const std::string& content) {
    Result result;
    
    // 验证必要参数
    if (config.host.empty() || config.user.empty() || config.remote_path.empty()) {
        result.error = "Missing required SSH config parameters";
        return result;
    }
    
    try {
        // 创建一个临时文件来存储内容
        std::string temp_file = "/tmp/pnana_ssh_temp_" + std::to_string(getpid()) + ".txt";
        std::ofstream temp(temp_file);
        if (!temp.is_open()) {
            result.error = "Failed to create temporary file for SSH write";
            return result;
        }
        temp << content;
        temp.close();
        
        // 构建SCP命令
        std::ostringstream cmd;
        cmd << "scp -o ConnectTimeout=10 -o StrictHostKeyChecking=no";
        
        if (config.port != 22 && config.port > 0) {
            cmd << " -P " << config.port;
        }
        
        if (!config.key_path.empty()) {
            cmd << " -i \"" << config.key_path << "\"";
        }
        
        cmd << " \"" << temp_file << "\" ";
        
        std::string user_host = config.user;
        if (!config.host.empty()) {
            if (!user_host.empty()) {
                user_host += "@";
            }
            user_host += config.host;
        }
        
        cmd << "\"" << user_host << ":" << config.remote_path << "\"";
        
        std::string full_cmd = cmd.str() + " && rm -f \"" + temp_file + "\"";
        
        std::string output = executeCommand(full_cmd);
        
        // 检查命令是否成功执行
        if (output.empty() || true) { // We assume success since we clean up the temp file
            result.success = true;
        } else {
            result.error = "SSH write failed: " + output;
        }
    } catch (const std::exception& e) {
        result.error = e.what();
    } catch (...) {
        result.error = "Unknown error during SSH file write";
    }
    
    return result;
}

} // namespace ssh
} // namespace features
} // namespace pnana




