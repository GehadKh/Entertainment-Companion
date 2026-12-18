#pragma once

#include <lvgl.h>
#include <string_view>

// All calls run on the LVGL task or under the display lock.
class OledEyes {
public:
    void Attach(lv_obj_t* face);
    bool SetEmotion(std::string_view name);
    void SetStyle(std::string_view name);
    const char* NextStyle();

private:
    enum class Style { Classic, Pip, Rivet, Pixel };
    enum class Mood { Icon, Normal, Happy, Surprised, Sad, Angry, Curious, Wink, Sleepy };
    // Robot eyelids use full-size pixel units. Scale at draw time when a caption appears.
    struct Lid {
        int height = 30;
        int slope = 0;
        int smile = 0;
        int rise = 0;
        bool operator==(const Lid&) const = default;
    };
    struct Pose {
        int gaze = 0;
        int lift = 0;
        int blink = 0;
        int mouth = 0;
        int yawn = 0;
        bool attentive = false;
        bool speaking = false;
        Lid left;
        Lid right;
        bool operator==(const Pose&) const = default;
    };

    lv_obj_t* face_ = nullptr;
    lv_timer_t* timer_ = nullptr;
    Style style_ = Style::Classic;
    Mood mood_ = Mood::Icon;
    Pose pose_;
    int ticks_ = 0;
    int until_blink_ = 36;
    int idle_ticks_ = 0;

    void Tick();
    Lid AnimateLid(const Lid& current, int side, const Pose& next) const;
    void Draw(lv_layer_t* layer) const;
    void DrawPip(lv_layer_t* layer, int cx, int cy, bool compact) const;
    void DrawRobot(lv_layer_t* layer, int cx, int cy, bool compact) const;
    void DrawMouth(lv_layer_t* layer, int cx, int y, bool compact) const;
};
