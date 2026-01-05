#ifndef PNANA_UI_TERMINAL_UI_H
#define PNANA_UI_TERMINAL_UI_H

#include "features/terminal.h"
#include "features/terminal/tmux_terminal.h"  // Include for TmuxTerminal
#include <ftxui/dom/elements.hpp>

namespace pnana {
namespace ui {

ftxui::Element renderTerminal(features::TmuxTerminal& terminal, int height);

} // namespace ui
} // namespace pnana

#endif // PNANA_UI_TERMINAL_UI_H

