#pragma once

#include "desk_clock.h"
#include "display/oled_display.h"
#include "mcp_server.h"

// Use the existing status line. Volume and face notifications hide its children
// automatically, and the pet and conversation keep the full content area.
class ClockDisplay : public OledDisplay {
public:
    using OledDisplay::OledDisplay;
    bool SetEmotion(const char* emotion) override;
    void ShowClock(const DeskClock::Readout& screen);
    bool ClockVisible();
    bool AlertVisible() const { return shown_.alert; }

private:
    lv_obj_t* label_ = nullptr;
    lv_obj_t* progress_ = nullptr;
    DeskClock::Readout shown_;
    bool neutral_ = true;
    bool celebrating_ = false;
};

class TimeTools {
public:
    void Register(ClockDisplay* display);
    void OnAction();

private:
    DeskClock clock_;
    ClockDisplay* display_ = nullptr;
    esp_timer_handle_t timer_ = nullptr;

    ToolResult Command(DeskClock::View view, const PropertyList& properties, int value);
    void Refresh();
};
