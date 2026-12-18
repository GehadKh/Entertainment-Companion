#include "sdkconfig.h"

#ifdef CONFIG_OLED_SSD1306_128X64
#include "time_tools.h"

#include <algorithm>

#include "application.h"
#include "assets/lang_config.h"

namespace {
int64_t NowMs() { return esp_timer_get_time() / 1000; }
}  // namespace

bool ClockDisplay::SetEmotion(const char* emotion) {
    DisplayLockGuard lock(this);
    if (!lock) {
        return false;
    }
    // A new chat expression or system icon takes precedence over the celebration.
    celebrating_ = false;
    neutral_ = emotion && std::string_view(emotion) == "neutral";
    return OledDisplay::SetEmotion(emotion);
}

void ClockDisplay::ShowClock(const DeskClock::Readout& screen) {
    if (screen == shown_ || !IsSetupUICalled()) {
        return;
    }
    // Avoid extra OLED transfers from a running stopwatch behind the video.
    if (!screen.alert && !shown_.alert && Application::GetInstance().LocalPlaybackPositionMs()) {
        return;
    }
    DisplayLockGuard lock(this);
    if (!lock || !status_label_) {
        return;
    }
    if (!label_) {
        label_ = lv_label_create(status_label_);
        lv_obj_set_size(label_, 96, 16);
        lv_obj_set_style_bg_opa(label_, LV_OPA_COVER, 0);
        lv_obj_set_style_text_align(label_, LV_TEXT_ALIGN_CENTER, 0);
        lv_label_set_long_mode(label_, LV_LABEL_LONG_CLIP);
        progress_ = lv_obj_create(label_);
        lv_obj_remove_style_all(progress_);
        lv_obj_set_style_bg_opa(progress_, LV_OPA_COVER, 0);
        lv_obj_set_style_bg_color(progress_, lv_color_black(), 0);
        lv_obj_align(progress_, LV_ALIGN_BOTTOM_LEFT, 0, 0);
    }
    if (screen.alert != shown_.alert) {
        // A brief alert can appear over a movie without touching its frames or audio.
        lv_obj_set_parent(label_, screen.alert ? lv_layer_top() : status_label_);
        if (screen.alert && neutral_ &&
            Application::GetInstance().GetDeviceState() == kDeviceStateIdle) {
            celebrating_ = OledDisplay::SetEmotion("happy");
        } else if (celebrating_) {
            OledDisplay::SetEmotion("neutral");
            celebrating_ = false;
        }
    }
    shown_ = screen;
    lv_obj_set_flag(label_, LV_OBJ_FLAG_HIDDEN, !shown_.text[0]);
    lv_obj_align(label_, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_bg_color(label_, shown_.inverted ? lv_color_black() : lv_color_white(), 0);
    lv_obj_set_style_text_color(label_, shown_.inverted ? lv_color_white() : lv_color_black(), 0);
    lv_label_set_text_static(label_, shown_.text);
    lv_obj_set_flag(progress_, LV_OBJ_FLAG_HIDDEN, shown_.progress < 0);
    if (shown_.progress >= 0) {
        lv_obj_set_size(progress_, (shown_.progress * 96 + 99) / 100, 1);
    }
}

bool ClockDisplay::ClockVisible() {
    if (!label_ || !shown_.text[0]) {
        return false;
    }
    DisplayLockGuard lock(this);
    return lock && lv_obj_is_visible(label_) &&
           (shown_.alert || !Application::GetInstance().LocalPlaybackPositionMs());
}

void TimeTools::Register(ClockDisplay* display) {
    display_ = display;
    // MCP handlers already run on the main task. Keep the timer and GPIO
    // callbacks on that same path so there is only one writer to the clocks.
    const esp_timer_create_args_t args = {
        .callback =
            [](void* arg) {
                auto* self = static_cast<TimeTools*>(arg);
                Application::GetInstance().Schedule([self]() { self->Refresh(); });
            },
        .arg = this,
        .name = "desk_clock",
    };
    if (esp_timer_create(&args, &timer_) != ESP_OK) {
        ESP_LOGE("TimeTools", "Cannot create clock timer");
        return;
    }
    auto& server = McpServer::GetInstance();
    const auto action = Property("action", kPropertyTypeString).SetMaxLength(16);
    server.AddTool(
        "self.timer.control",
        "Control the local countdown timer. Actions include start (replace the timer), add "
        "(extend), pause, resume, status (time left), show, hide (keep running), cancel "
        "or dismiss (finished timer). For start and add convert durations to whole seconds.",
        PropertyList(
            {action, Property("seconds", kPropertyTypeInteger, 0, 0, DeskClock::kMaxSeconds)}),
        [this](const PropertyList& args) {
            return Command(DeskClock::View::Timer, args, args["seconds"].value<int>());
        });
    server.AddTool("self.stopwatch.control",
                   "Control the local stopwatch. Actions include start, pause, resume, stop (keep "
                   "elapsed time), "
                   "lap (record a split while running), status (elapsed and last lap), show, hide "
                   "(keep timing) or reset (clear elapsed time and laps).",
                   PropertyList({action}), [this](const PropertyList& args) {
                       return Command(DeskClock::View::Stopwatch, args, 0);
                   });
    server.AddTool(
        "self.counter.control",
        "Control the local tally counter. Actions include start or set to value (default zero), "
        "increment or decrement by one, add or subtract a positive value, status, show, hide "
        "(keep the count), or reset to zero.",
        PropertyList({action, Property("value", kPropertyTypeInteger, 0, -DeskClock::kMaxCount,
                                       DeskClock::kMaxCount)}),
        [this](const PropertyList& args) {
            return Command(DeskClock::View::Counter, args, args["value"].value<int>());
        });
}

ToolResult TimeTools::Command(DeskClock::View view, const PropertyList& properties, int value) {
    auto result = clock_.Command(view, properties["action"].value<std::string>(), value, NowMs());
    Refresh();
    if (!result) {
        return std::unexpected(result.error());
    }
    return std::move(*result);
}

void TimeTools::OnAction() {
    if (display_ && display_->ClockVisible()) {
        clock_.Action(NowMs());
        Refresh();
    }
}

void TimeTools::Refresh() {
    const auto now = NowMs();
    clock_.Update(now);
    if (display_) {
        display_->ShowClock(clock_.Screen(now));
    }

    // Never push the alert into an active TTS or music queue. The short built-in
    // success sound fits in the empty playback queue.
    auto& app = Application::GetInstance();
    if (clock_.ChimePending() && app.GetDeviceState() == kDeviceStateIdle &&
        app.GetAudioService().IsPlaybackIdle()) {
        clock_.Chimed();
        app.PlaySound(Lang::Sounds::OGG_SUCCESS);
    }

    // Rearm only after this task has run. No backlog of ticks if the display is busy.
    esp_timer_stop(timer_);
    const int delay = clock_.NextUpdateMs(now);
    if (delay > 0) {
        const auto remaining = std::max<int64_t>(1, now + delay - NowMs());
        ESP_ERROR_CHECK(esp_timer_start_once(timer_, remaining * 1000));
    }
}
#endif
