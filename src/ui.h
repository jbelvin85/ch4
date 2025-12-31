#pragma once
#include <string>
#include <vector>
#include <functional>

struct MenuItem {
    std::string label;
    std::function<void()> onSelect;
};

struct MenuList {
    std::vector<MenuItem> items;
    int index=0;
    void next(){ if(!items.empty()) index = (index+1)%items.size(); }
    void prev(){ if(!items.empty()) index = (index-1+items.size())%items.size(); }
    void activate(){ if(!items.empty() && items[index].onSelect) items[index].onSelect(); }
};

struct TextInput {
    std::string label;
    std::string value;
    bool active=false;
    void addChar(char c){ value.push_back(c); }
    void backspace(){ if(!value.empty()) value.pop_back(); }
};

struct Slider {
    std::string label;
    int value=50;
    int min=0;
    int max=100;
    void inc(int d=1){ value = std::min(max, value+d); }
    void dec(int d=1){ value = std::max(min, value-d); }
};

struct Toggle {
    std::string label;
    bool value=false;
    void flip(){ value=!value; }
};

struct Toast {
    std::string text;
    float timer=0;
};
