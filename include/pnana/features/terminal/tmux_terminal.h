#ifndef PNANA_FEATURES_TERMINAL_TMUX_H
#define PNANA_FEATURES_TERMINAL_TMUX_H

#include <string>
#include <vector>
#include <deque>
#include <memory>
#include <map>
#include "ui/theme.h"
#include "features/terminal.h"  // Include to get TerminalLine definition
#include <ftxui/dom/elements.hpp>

namespace pnana {
namespace features {

// 终端面板
struct TerminalPanel {
    std::string id;
    std::string name;
    std::string current_directory;
    std::string current_command;
    std::vector<TerminalLine> output_lines;
    std::deque<std::string> command_history;
    size_t history_index;
    std::string current_input;
    size_t cursor_position;
    bool is_active;
    int width;   // 相对宽度
    int height;  // 相对高度
    int x;       // 位置坐标
    int y;       // 位置坐标
    
    TerminalPanel(const std::string& panel_id) 
        : id(panel_id), name("Terminal " + panel_id), current_directory("."),
          history_index(0), current_input(""), cursor_position(0), 
          is_active(false), width(1), height(1), x(0), y(0) {}
};

// tmux-like 终端管理器
class TmuxTerminal {
public:
    explicit TmuxTerminal(ui::Theme& theme);
    
    // 显示/隐藏
    void setVisible(bool visible);
    bool isVisible() const { return visible_; }
    void toggle() { visible_ = !visible_; }
    
    // 面板管理
    void createHorizontalSplit();
    void createVerticalSplit();
    void closeActivePanel();
    void switchToNextPanel();
    void switchToPrevPanel();
    
    // 面板选择
    void selectPanel(size_t index);
    void selectPanelById(const std::string& id);
    
    // 命令输入
    void handleInput(const std::string& input);
    void handleKeyEvent(const std::string& key);
    
    // Tab 补全
    bool handleTabCompletion();
    
    // 执行命令
    void executeCommand(const std::string& command);
    
    // 渲染
    ftxui::Element render(int width, int height);
    
    // 获取当前活动面板
    TerminalPanel* getActivePanel();
    const TerminalPanel* getActivePanel() const;
    
    // 获取所有面板
    const std::vector<TerminalPanel>& getPanels() const { return panels_; }
    
    // 获取方法（供UI使用）
    ui::Theme& getTheme() const { return theme_; }
    size_t getActivePanelIndex() const { return active_panel_index_; }
    
    // Methods for compatibility with Terminal class
    std::string getCurrentInput() const;
    size_t getCursorPosition() const;
    void setCursorPosition(size_t pos);
    ftxui::Element render(int height);  // For compatibility with original Terminal interface
    
    // Tmux 特定命令
    void handleTmuxCommand(const std::string& command);

private:
    ui::Theme& theme_;
    bool visible_;
    std::vector<TerminalPanel> panels_;
    size_t active_panel_index_;
    
    // 面板布局
    bool horizontal_split_mode;  // true 为水平分割，false 为垂直分割
    
    // 辅助方法
    void addOutputLineToActivePanel(const std::string& line, bool is_command = false);
    void updatePanelLayout(int width, int height);
    std::string generatePanelId();
    void clearActivePanel();
    std::string buildPromptForPanel(const TerminalPanel& panel) const;
};

} // namespace features
} // namespace pnana

#endif // PNANA_FEATURES_TERMINAL_TMUX_H