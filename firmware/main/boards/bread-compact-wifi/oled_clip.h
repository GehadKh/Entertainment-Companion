#pragma once

#include <lvgl.h>

#include <algorithm>
#include <memory>
#include <new>

#include "application.h"
#include "assets.h"
#include "display/display.h"
#include "mcp_server.h"

class OledClip {
public:
    void RegisterTool(Display* display) {
        McpServer::GetInstance().AddTool(
            "self.media.play_bad_apple",
            "Play the full Bad Apple!! song and its silhouette video on this device. "
            "Use for requests like 'play Bad Apple' or 'show the Bad Apple video'. "
            "Playback starts immediately. No spoken introduction is needed.",
            PropertyList(), [this, display](const PropertyList&) -> ToolResult {
                auto& app = Application::GetInstance();
                auto& assets = Assets::GetInstance();
                void* audio = nullptr;
                void* video = nullptr;
                size_t audio_size = 0;
                size_t video_size = 0;
                if (!assets.GetAssetData("clip.ogg", audio, audio_size) || !audio_size ||
                    !assets.GetAssetData("clip.frames", video, video_size) || !video_size ||
                    video_size % kFrameBytes != 0) {
                    return std::unexpected("Missing Bad Apple assets. Flash the full project.");
                }
                if (!app.PlayLocalAudio({static_cast<const char*>(audio), audio_size})) {
                    return std::unexpected("The audio player is busy.");
                }
                if (display && display->width() == kWidth && display->height() == kHeight &&
                    display->IsSetupUICalled() &&
                    Show(display, static_cast<const char*>(audio),
                         static_cast<const uint8_t*>(video), video_size / kFrameBytes)) {
                    return std::string("Playing Bad Apple with video.");
                }
                return std::string("Playing Bad Apple with audio only.");
            });
    }

private:
    static constexpr size_t kWidth = 128;
    static constexpr size_t kHeight = 64;
    static constexpr size_t kFrameBytes = kWidth * kHeight / 8;
    static constexpr uint32_t kFrameMs = 60;

    const char* source_ = nullptr;
    const uint8_t* frames_ = nullptr;
    size_t count_ = 0;
    size_t current_ = 0;
    std::unique_ptr<uint16_t[]> pixels_;
    lv_image_dsc_t image_{};
    lv_obj_t* overlay_ = nullptr;
    lv_timer_t* timer_ = nullptr;

    bool Show(Display* display, const char* source, const uint8_t* frames, size_t count) {
        DisplayLockGuard lock(display);
        if (!lock || !lv_screen_active()) {
            return false;
        }
        source_ = source;
        frames_ = frames;
        count_ = count;
        current_ = count;
        if (!overlay_) {
            pixels_.reset(new (std::nothrow) uint16_t[kWidth * kHeight]);
            if (!pixels_) {
                return false;
            }
            timer_ = lv_timer_create(
                [](lv_timer_t* timer) {
                    static_cast<OledClip*>(lv_timer_get_user_data(timer))->Refresh();
                },
                20, this);
            if (!timer_) {
                pixels_.reset();
                return false;
            }
            image_.header.magic = LV_IMAGE_HEADER_MAGIC;
            image_.header.cf = LV_COLOR_FORMAT_RGB565;
            image_.header.w = kWidth;
            image_.header.h = kHeight;
            image_.header.stride = kWidth * sizeof(uint16_t);
            image_.data_size = kHeight * image_.header.stride;
            image_.data = reinterpret_cast<const uint8_t*>(pixels_.get());
            overlay_ = lv_image_create(lv_screen_active());
            if (!overlay_) {
                lv_timer_delete(timer_);
                timer_ = nullptr;
                pixels_.reset();
                return false;
            }
            lv_image_set_src(overlay_, &image_);
            lv_obj_center(overlay_);
        }
        Refresh();
        return overlay_ != nullptr;
    }

    // Follow the packet reaching the speaker, even after a slow I2C refresh.
    // All drawing and cleanup run with the LVGL lock held.
    void Refresh() {
        const auto ms = Application::GetInstance().LocalPlaybackPositionMs(source_);
        if (!ms) {
            lv_timer_delete(timer_);
            timer_ = nullptr;
            lv_obj_delete(overlay_);
            overlay_ = nullptr;
            pixels_.reset();
            return;
        }
        const size_t frame = std::min<size_t>(*ms / kFrameMs, count_ - 1);
        if (current_ == frame) {
            return;
        }
        current_ = frame;
        const uint8_t* bits = frames_ + frame * kFrameBytes;
        // The ESP monochrome port lights black RGB565 pixels.
        for (size_t i = 0; i < kWidth * kHeight; ++i) {
            pixels_[i] = (bits[i / 8] & (0x80 >> (i % 8))) ? 0 : 0xffff;
        }
        lv_obj_invalidate(overlay_);
    }
};
