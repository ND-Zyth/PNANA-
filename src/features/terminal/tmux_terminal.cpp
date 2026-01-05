#include "features/terminal/tmux_terminal.h"
#include "features/terminal/terminal_parser.h"
#include "features/terminal/terminal_builtin.h"
#include "features/terminal/terminal_shell.h"
#include "features/terminal/terminal_utils.h"
#include "features/terminal/terminal_completion.h"
#include "ui/icons.h"
#include <ftxui/dom/elements.hpp>
#include <unistd.h>
#include <cstdlib>
#include <sstream>
#include <algorithm>

using namespace ftxui;

namespace pnana {
namespace features {

TmuxTerminal::TmuxTerminal(ui::Theme& theme)
    : theme_(theme), visible_(false), active_panel_index_(0), 
      horizontal_split_mode(false) {
    
    // 初始化第一个面板
    panels_.emplace_back("0");
    
    // 获取当前目录
    char* cwd = getcwd(nullptr, 0);
    if (cwd) {
        panels_[0].current_directory = cwd;
        free(cwd);
    }
    
    // 设置第一个面板为活动面板
    if (!panels_.empty()) {
        panels_[0].is_active = true;
    }
}

void TmuxTerminal::setVisible(bool visible) {
    visible_ = visible;
    if (visible && !panels_.empty()) {
        // 重置所有面板历史索引
        for (auto& panel : panels_) {
            panel.history_index = 0;
        }
    }
}

void TmuxTerminal::createHorizontalSplit() {
    if (panels_.size() >= 4) {
        // 限制最多4个面板
        return;
    }
    
    // 创建新面板
    std::string new_id = generatePanelId();
    panels_.emplace_back(new_id);
    
    // 获取当前目录作为新面板的目录
    char* cwd = getcwd(nullptr, 0);
    if (cwd) {
        panels_.back().current_directory = cwd;
        free(cwd);
    }
    
    // 更新活动面板
    size_t old_active = active_panel_index_;
    active_panel_index_ = panels_.size() - 1;
    
    // 设置新面板为活动面板，其他为非活动
    for (size_t i = 0; i < panels_.size(); ++i) {
        panels_[i].is_active = (i == active_panel_index_);
    }
}

void TmuxTerminal::createVerticalSplit() {
    if (panels_.size() >= 4) {
        // 限制最多4个面板
        return;
    }
    
    // 创建新面板
    std::string new_id = generatePanelId();
    panels_.emplace_back(new_id);
    
    // 获取当前目录作为新面板的目录
    char* cwd = getcwd(nullptr, 0);
    if (cwd) {
        panels_.back().current_directory = cwd;
        free(cwd);
    }
    
    // 更新活动面板
    size_t old_active = active_panel_index_;
    active_panel_index_ = panels_.size() - 1;
    
    // 设置新面板为活动面板，其他为非活动
    for (size_t i = 0; i < panels_.size(); ++i) {
        panels_[i].is_active = (i == active_panel_index_);
    }
}

void TmuxTerminal::closeActivePanel() {
    if (panels_.size() <= 1) {
        // 至少保留一个面板
        return;
    }
    
    panels_.erase(panels_.begin() + active_panel_index_);
    
    // 调整活动面板索引
    if (active_panel_index_ >= panels_.size()) {
        active_panel_index_ = panels_.size() - 1;
    }
    
    // 确保至少有一个面板是活动的
    if (!panels_.empty()) {
        for (size_t i = 0; i < panels_.size(); ++i) {
            panels_[i].is_active = false;
        }
        panels_[active_panel_index_].is_active = true;
    }
}

void TmuxTerminal::switchToNextPanel() {
    if (panels_.size() <= 1) {
        return;
    }
    
    active_panel_index_ = (active_panel_index_ + 1) % panels_.size();
    
    // 更新活动状态
    for (size_t i = 0; i < panels_.size(); ++i) {
        panels_[i].is_active = (i == active_panel_index_);
    }
}

void TmuxTerminal::switchToPrevPanel() {
    if (panels_.size() <= 1) {
        return;
    }
    
    if (active_panel_index_ == 0) {
        active_panel_index_ = panels_.size() - 1;
    } else {
        active_panel_index_--;
    }
    
    // 更新活动状态
    for (size_t i = 0; i < panels_.size(); ++i) {
        panels_[i].is_active = (i == active_panel_index_);
    }
}

void TmuxTerminal::selectPanel(size_t index) {
    if (index < panels_.size()) {
        active_panel_index_ = index;
        
        // 更新活动状态
        for (size_t i = 0; i < panels_.size(); ++i) {
            panels_[i].is_active = (i == active_panel_index_);
        }
    }
}

void TmuxTerminal::selectPanelById(const std::string& id) {
    for (size_t i = 0; i < panels_.size(); ++i) {
        if (panels_[i].id == id) {
            active_panel_index_ = i;
            
            // 更新活动状态
            for (size_t j = 0; j < panels_.size(); ++j) {
                panels_[j].is_active = (j == active_panel_index_);
            }
            break;
        }
    }
}

void TmuxTerminal::handleInput(const std::string& input) {
    if (!panels_.empty() && active_panel_index_ < panels_.size()) {
        auto& panel = panels_[active_panel_index_];
        panel.current_input = input;
        
        // 保持光标位置在有效范围内
        if (panel.cursor_position > panel.current_input.length()) {
            panel.cursor_position = panel.current_input.length();
        }
    }
}

void TmuxTerminal::handleKeyEvent(const std::string& key) {
    if (panels_.empty() || active_panel_index_ >= panels_.size()) {
        return;
    }
    
    auto& panel = panels_[active_panel_index_];
    
    if (key == "ArrowLeft") {
        if (panel.cursor_position > 0) {
            panel.cursor_position--;
        }
    } else if (key == "ArrowRight") {
        if (panel.cursor_position < panel.current_input.length()) {
            panel.cursor_position++;
        }
    } else if (key == "Home") {
        panel.cursor_position = 0;
    } else if (key == "End") {
        panel.cursor_position = panel.current_input.length();
    } else if (key == "ArrowUp") {
        // 浏览命令历史
        if (!panel.command_history.empty()) {
            if (panel.history_index < panel.command_history.size()) {
                panel.history_index++;
            }
            if (panel.history_index > 0 && panel.history_index <= panel.command_history.size()) {
                panel.current_input = panel.command_history[panel.command_history.size() - panel.history_index];
                panel.cursor_position = panel.current_input.length();
            }
        }
    } else if (key == "ArrowDown") {
        // 浏览命令历史（向下）
        if (panel.history_index > 0) {
            panel.history_index--;
            if (panel.history_index == 0) {
                panel.current_input = "";
            } else {
                panel.current_input = panel.command_history[panel.command_history.size() - panel.history_index];
            }
            panel.cursor_position = panel.current_input.length();
        }
    } else if (key == "Backspace") {
        if (panel.cursor_position > 0) {
            panel.current_input.erase(panel.cursor_position - 1, 1);
            panel.cursor_position--;
        }
    } else if (key == "Delete") {
        if (panel.cursor_position < panel.current_input.length()) {
            panel.current_input.erase(panel.cursor_position, 1);
        }
    }
}

bool TmuxTerminal::handleTabCompletion() {
    if (panels_.empty() || active_panel_index_ >= panels_.size()) {
        return false;
    }
    
    auto& panel = panels_[active_panel_index_];
    
    std::string completed;
    size_t new_pos;
    
    bool success = terminal::TerminalCompletion::complete(
        panel.current_input, 
        panel.cursor_position,
        panel.current_directory,
        completed,
        new_pos
    );
    
    if (success) {
        panel.current_input = completed;
        panel.cursor_position = new_pos;
        return true;
    }
    
    return false;
}

void TmuxTerminal::executeCommand(const std::string& command) {
    if (panels_.empty() || active_panel_index_ >= panels_.size()) {
        return;
    }
    
    auto& panel = panels_[active_panel_index_];
    
    if (command.empty()) {
        // 空命令，不添加任何输出，输入行会显示提示符
        return;
    }
    
    // 检查是否是 tmux 特定命令
    if (command[0] == ':') {
        handleTmuxCommand(command);
        return;
    }
    
    using namespace terminal;
    
    // 检查是否是后台命令
    std::string cmd;
    bool is_background = CommandParser::isBackgroundCommand(command, cmd);
    
    // 添加到历史
        if (panel.command_history.empty() || panel.command_history.back() != command) {
            panel.command_history.push_back(command);
            const size_t max_history_size = 100;
            if (panel.command_history.size() > max_history_size) {
                panel.command_history.pop_front();
            }
        }
        panel.history_index = 0;
        
        // 显示命令（带提示符）
        std::string prompt = buildPromptForPanel(panel);
        addOutputLineToActivePanel(prompt + command, true);
        
        // 特殊处理：cd 命令需要更新当前目录
        std::vector<std::string> args = CommandParser::parse(cmd);
        if (!args.empty() && args[0] == "cd") {
            // cd 命令需要特殊处理，因为它需要改变终端的工作目录
            std::vector<TerminalLine> temp_output_lines;  // 临时变量
            std::string cd_result = BuiltinCommandExecutor::execute("cd", 
                                                                     args.size() > 1 ? std::vector<std::string>(args.begin() + 1, args.end()) : std::vector<std::string>(),
                                                                     panel.current_directory, 
                                                                     temp_output_lines);
            // 将临时结果复制到面板输出
            for (const auto& temp_line : temp_output_lines) {
                addOutputLineToActivePanel(temp_line.content, temp_line.is_command);
            }
            
            // cd 命令通常没有输出，但如果有错误会返回错误信息
            if (!cd_result.empty()) {
                std::istringstream iss(cd_result);
                std::string line;
                while (std::getline(iss, line)) {
                    addOutputLineToActivePanel(line, false);
                }
            }
            return;
        }
    
    // 特殊处理：clear 命令需要清空输出
    if (!args.empty() && (args[0] == "clear" || args[0] == "cls")) {
        clearActivePanel();
        return;
    }
    
    // 所有其他命令都通过 shell 执行
    std::string result = ShellCommandExecutor::executeShellCommand(cmd, is_background, panel.current_directory);
    
    if (!result.empty()) {
        // 如果结果包含多行，需要分割
        std::istringstream iss(result);
        std::string line;
        while (std::getline(iss, line)) {
            addOutputLineToActivePanel(line, false);
        }
    }
}

Element TmuxTerminal::render(int width, int height) {
    if (!visible_ || panels_.empty()) {
        return text("");
    }
    
    auto& theme = getTheme();
    auto& colors = theme.getColors();
    
    // 如果只有一个面板，直接渲染
    if (panels_.size() == 1) {
        auto& panel = panels_[0];
        
        // 输出区域和输入行
        Elements output_lines;
        const auto& output_lines_data = panel.output_lines;
        
        // 计算可用高度：总高度 - 1（为输入行预留）
        int available_height = height - 3;  // 为边框和输入预留空间
        if (available_height < 1) {
            available_height = 1;
        }
        
        // 计算要显示的历史输出行数
        size_t output_count = output_lines_data.size();
        size_t start_line = 0;
        
        // 如果输出行数超过可用高度，只显示最近的输出
        if (output_count > static_cast<size_t>(available_height)) {
            start_line = output_count - available_height;
        }
        
        // 显示历史输出（确保不超过可用高度）
        for (size_t i = start_line; i < output_lines_data.size() && 
             (i - start_line) < static_cast<size_t>(available_height); ++i) {
            const auto& line = output_lines_data[i];
            Color line_color;
            if (line.is_command) {
                // 命令使用绿色（类似bash/zsh）
                line_color = Color::Green;
            } else {
                // 输出使用前景色
                line_color = colors.foreground;
            }
            output_lines.push_back(
                text(line.content) | color(line_color)
            );
        }
        
        // 构建面板边框和标题
        std::string title = panel.name + " [" + std::to_string(active_panel_index_ + 1) + "/" + std::to_string(panels_.size()) + "]";
        if (panel.is_active) {
            title = "[" + title + "]";
        }
        
        Element output_area = vbox(output_lines) | flex;
        Element title_bar = text(title) | color(Color::White) | bgcolor(Color::Blue) | bold;
        
        // 输入行
        std::string current_input = panel.current_input;
        size_t cursor_position = panel.cursor_position;
        
        std::string before_cursor = current_input.substr(0, cursor_position);
        std::string cursor_char = cursor_position < current_input.length() ? 
                                  current_input.substr(cursor_position, 1) : " ";
        std::string after_cursor = cursor_position < current_input.length() ? 
                                   current_input.substr(cursor_position + 1) : "";
        
        Elements input_elements;
        
        // 构建输入提示符
        std::string prompt = buildPromptForPanel(panel);
        input_elements.push_back(text(prompt) | color(Color::Green) | bold);
        
        // 用户输入
        input_elements.push_back(text(before_cursor) | color(Color::White));
        
        // 光标
        if (cursor_position < current_input.length()) {
            input_elements.push_back(
                text(cursor_char) | 
                bgcolor(Color::Green) | 
                color(Color::Black) | 
                bold
            );
            input_elements.push_back(text(after_cursor) | color(Color::White));
        } else {
            input_elements.push_back(
                text("│") | 
                color(Color::Green) | 
                bold
            );
        }
        
        Element input_line = hbox(input_elements);
        
        return vbox({
            title_bar,
            output_area,
            separator(),
            input_line
        }) | border | size(HEIGHT, EQUAL, height) | size(WIDTH, EQUAL, width);
    } else {
        // 多个面板 - 创建网格布局
        std::vector<Element> panel_elements;
        
        // 计算面板布局
        updatePanelLayout(width, height);
        
        // 为每个面板创建元素
        for (size_t i = 0; i < panels_.size(); ++i) {
            auto& panel = panels_[i];
            
            // 输出区域
            Elements output_lines;
            const auto& output_lines_data = panel.output_lines;
            
            // 计算可用高度
            int available_height = panel.height - 3;  // 为边框和输入预留空间
            if (available_height < 1) {
                available_height = 1;
            }
            
            // 计算要显示的历史输出行数
            size_t output_count = output_lines_data.size();
            size_t start_line = 0;
            
            if (output_count > static_cast<size_t>(available_height)) {
                start_line = output_count - available_height;
            }
            
            // 显示历史输出
            for (size_t j = start_line; j < output_lines_data.size() && 
                 (j - start_line) < static_cast<size_t>(available_height); ++j) {
                const auto& line = output_lines_data[j];
                Color line_color;
                if (line.is_command) {
                    line_color = Color::Green;
                } else {
                    line_color = colors.foreground;
                }
                output_lines.push_back(
                    text(line.content) | color(line_color)
                );
            }
            
            // 构建面板标题
            std::string title = panel.name + " [" + std::to_string(i + 1) + "/" + std::to_string(panels_.size()) + "]";
            if (panel.is_active) {
                title = "[" + title + "]";
            }
            
            Element output_area = vbox(output_lines) | flex;
            Element title_bar = text(title) | color(Color::White) | bgcolor(panel.is_active ? Color::Blue : Color::Black) | bold;
            
            // 面板输入行
            std::string current_input = panel.current_input;
            size_t cursor_position = panel.cursor_position;
            
            std::string before_cursor = current_input.substr(0, cursor_position);
            std::string cursor_char = cursor_position < current_input.length() ? 
                                      current_input.substr(cursor_position, 1) : " ";
            std::string after_cursor = cursor_position < current_input.length() ? 
                                       current_input.substr(cursor_position + 1) : "";
            
            Elements input_elements;
            std::string prompt = buildPromptForPanel(panel);
            input_elements.push_back(text(prompt) | color(Color::Green) | bold);
            input_elements.push_back(text(before_cursor) | color(Color::White));
            
            if (cursor_position < current_input.length()) {
                input_elements.push_back(
                    text(cursor_char) | 
                    bgcolor(Color::Green) | 
                    color(Color::Black) | 
                    bold
                );
                input_elements.push_back(text(after_cursor) | color(Color::White));
            } else {
                input_elements.push_back(
                    text("│") | 
                    color(Color::Green) | 
                    bold
                );
            }
            
            Element input_line = hbox(input_elements);
            
            Element panel_element = vbox({
                title_bar,
                output_area,
                separator(),
                input_line
            }) | border;
            
            panel_elements.push_back(std::move(panel_element));
        }
        
        // 根据面板数量创建网格布局
        if (panels_.size() == 2) {
            return hbox({
                panel_elements[0] | flex,
                panel_elements[1] | flex
            }) | size(HEIGHT, EQUAL, height) | size(WIDTH, EQUAL, width);
        } else if (panels_.size() == 3) {
            return vbox({
                panel_elements[0] | flex,
                hbox({
                    panel_elements[1] | flex,
                    panel_elements[2] | flex
                }) | flex
            }) | size(HEIGHT, EQUAL, height) | size(WIDTH, EQUAL, width);
        } else if (panels_.size() == 4) {
            return vbox({
                hbox({
                    panel_elements[0] | flex,
                    panel_elements[1] | flex
                }) | flex,
                hbox({
                    panel_elements[2] | flex,
                    panel_elements[3] | flex
                }) | flex
            }) | size(HEIGHT, EQUAL, height) | size(WIDTH, EQUAL, width);
        } else {
            // 作为后备，使用单个面板布局
            return panel_elements[0];
        }
    }
}

TerminalPanel* TmuxTerminal::getActivePanel() {
    if (!panels_.empty() && active_panel_index_ < panels_.size()) {
        return &panels_[active_panel_index_];
    }
    return nullptr;
}

const TerminalPanel* TmuxTerminal::getActivePanel() const {
    if (!panels_.empty() && active_panel_index_ < panels_.size()) {
        return &panels_[active_panel_index_];
    }
    return nullptr;
}

void TmuxTerminal::addOutputLineToActivePanel(const std::string& line, bool is_command) {
    if (!panels_.empty() && active_panel_index_ < panels_.size()) {
        auto& panel = panels_[active_panel_index_];
        panel.output_lines.emplace_back(line, is_command);
        
        // 限制输出行数
        const size_t max_output_lines = 1000;
        if (panel.output_lines.size() > max_output_lines) {
            panel.output_lines.erase(panel.output_lines.begin(), 
                                   panel.output_lines.begin() + (panel.output_lines.size() - max_output_lines));
        }
    }
}

std::string TmuxTerminal::buildPromptForPanel(const TerminalPanel& panel) const {
    using namespace terminal;
    
    // 构建提示符字符串
    std::ostringstream oss;
    
    // 第一部分：用户名@主机名
    oss << TerminalUtils::getUsername() << "@" << TerminalUtils::getHostname();
    
    // 分隔符
    oss << " · ";
    
    // 第二部分：时间戳
    oss << TerminalUtils::getCurrentTime();
    
    // 分隔符
    oss << " · ";
    
    // 第三部分：目录路径
    std::string dir = TerminalUtils::simplifyPath(panel.current_directory);
    dir = TerminalUtils::truncatePath(dir, 25);
    oss << dir;
    
    // 第四部分：Git 分支（如果有）
    std::string git_branch = TerminalUtils::getGitBranch(panel.current_directory);
    if (!git_branch.empty()) {
        oss << " · git:" << git_branch;
    }
    
    // 提示符结束符号
    oss << " → ";
    
    return oss.str();
}

void TmuxTerminal::updatePanelLayout(int width, int height) {
    // 简单的布局算法
    // 更复杂的布局可能需要更精细的计算
    for (size_t i = 0; i < panels_.size(); ++i) {
        panels_[i].x = 0;
        panels_[i].y = 0;
        panels_[i].width = width;
        panels_[i].height = height;
    }
    
    // 特殊处理多面板布局
    if (panels_.size() == 2) {
        // 水平分割
        panels_[0].width = width / 2;
        panels_[1].width = width - panels_[0].width;
        panels_[1].x = panels_[0].width;
        
        for (auto& panel : panels_) {
            panel.height = height;
        }
    } else if (panels_.size() == 3) {
        // 一个上，两个下
        panels_[0].height = height / 2;
        panels_[1].height = height - panels_[0].height;
        panels_[2].height = panels_[1].height;
        
        panels_[1].width = width / 2;
        panels_[2].width = width - panels_[1].width;
        
        panels_[1].y = panels_[0].height;
        panels_[2].y = panels_[0].height;
        panels_[2].x = panels_[1].width;
    } else if (panels_.size() == 4) {
        // 2x2 网格
        panels_[0].width = width / 2;
        panels_[1].width = width - panels_[0].width;
        panels_[2].width = panels_[0].width;
        panels_[3].width = panels_[1].width;
        
        panels_[0].height = height / 2;
        panels_[1].height = panels_[0].height;
        panels_[2].height = height - panels_[0].height;
        panels_[3].height = panels_[2].height;
        
        panels_[1].x = panels_[0].width;
        panels_[2].y = panels_[0].height;
        panels_[3].x = panels_[2].width;
        panels_[3].y = panels_[0].height;
    }
}

std::string TmuxTerminal::generatePanelId() {
    return std::to_string(panels_.size());
}

void TmuxTerminal::clearActivePanel() {
    if (!panels_.empty() && active_panel_index_ < panels_.size()) {
        panels_[active_panel_index_].output_lines.clear();
    }
}

std::string TmuxTerminal::getCurrentInput() const {
    if (!panels_.empty() && active_panel_index_ < panels_.size()) {
        return panels_[active_panel_index_].current_input;
    }
    return "";
}

size_t TmuxTerminal::getCursorPosition() const {
    if (!panels_.empty() && active_panel_index_ < panels_.size()) {
        return panels_[active_panel_index_].cursor_position;
    }
    return 0;
}

void TmuxTerminal::setCursorPosition(size_t pos) {
    if (!panels_.empty() && active_panel_index_ < panels_.size()) {
        panels_[active_panel_index_].cursor_position = pos;
    }
}

ftxui::Element TmuxTerminal::render(int height) {
    // For compatibility, render with default width (screen width)
    // In the actual usage, the editor should provide proper dimensions
    // For now, we'll use a placeholder width and the provided height
    int default_width = 80;  // Use a default width, this will be overridden in actual usage
    return render(default_width, height);
}

void TmuxTerminal::handleTmuxCommand(const std::string& command) {
    // 解析 tmux 命令 (例如: :split-h, :split-v, :close, :next, :prev)
    std::string cmd = command.substr(1);  // 去掉冒号前缀
    
    if (cmd == "split-h" || cmd == "split-horiz" || cmd == "hsplit") {
        createHorizontalSplit();
    } else if (cmd == "split-v" || cmd == "split-vert" || cmd == "vsplit") {
        createVerticalSplit();
    } else if (cmd == "close" || cmd == "close-panel" || cmd == "x") {
        closeActivePanel();
    } else if (cmd == "next" || cmd == "next-panel" || cmd == "n") {
        switchToNextPanel();
    } else if (cmd == "prev" || cmd == "prev-panel" || cmd == "p") {
        switchToPrevPanel();
    } else if (cmd == "list" || cmd == "panels") {
        // 列出所有面板
        for (size_t i = 0; i < panels_.size(); ++i) {
            addOutputLineToActivePanel("Panel " + std::to_string(i + 1) + ": " + 
                                      panels_[i].name + " - " + panels_[i].current_directory, false);
        }
    }
}

} // namespace features
} // namespace pnana