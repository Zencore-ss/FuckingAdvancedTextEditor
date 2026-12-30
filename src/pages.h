#pragma once
#include "buffer.h"
#include <ncurses.h>
#include <optional>
#include <string>
#include <vector>

// Hide the cursor once for a modal page, not once per keypress.
class PageCursor {
    int previous;
public:
    PageCursor() : previous(curs_set(0)) {}
    ~PageCursor() { if (previous != ERR) curs_set(previous); }
    PageCursor(const PageCursor&) = delete;
    PageCursor& operator=(const PageCursor&) = delete;
};

struct MenuItem {
    std::string label;
    const char* description;
    std::string value{};
};

struct Menu {
    std::vector<MenuItem> items;
    int selected = 0;
    std::string feedback{};

    // Handle navigation and redraws, returning actions to the owning page.
    int read_key(const char* title, const char* hints, bool confirming = false);
    int top = 0;
    int detail_top = 0;
};

void show_help();
std::optional<TextTool> choose_tool(std::string& message, bool marking);
