#ifndef PNANA_FEATURES_SSH_SSH_CLIENT_H
#define PNANA_FEATURES_SSH_SSH_CLIENT_H

#include <string>

// 前向声明
namespace pnana {
namespace ui {
    struct SSHConfig;
}
}

namespace pnana {
namespace features {
namespace ssh {

// SSH 结果结构
struct Result {
    bool success;
    std::string content;
    std::string error;
    
    Result() : success(false), content(""), error("") {}
};

// SSH 客户端接口（纯 C++ 实现）
class Client {
public:
    Client();
    ~Client();
    
    // 连接到 SSH 服务器并读取文件
    Result readFile(const ui::SSHConfig& config);
    
    // 连接到 SSH 服务器并写入文件
    Result writeFile(const ui::SSHConfig& config, const std::string& content);
    
private:
    // 纯 C++ 实现，无需额外成员变量
};

} // namespace ssh
} // namespace features
} // namespace pnana

#endif // PNANA_FEATURES_SSH_SSH_CLIENT_H

