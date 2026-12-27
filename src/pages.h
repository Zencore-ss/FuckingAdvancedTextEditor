#pragma once
#include "buffer.h"
#include <optional>
#include <string>
#include <vector>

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
std::optional<TextTool> choose_tool(std::string& message);
