#include "oled_eyes.h"
#include "application.h"

#include <algorithm>
#include <cstdlib>
#include <iterator>

namespace {
// Persistent names in Style order. Only the selected name is saved to NVS.
constexpr const char* kStyles[] = {"Classic", "Pip", "Rivet", "Pixel"};
constexpr int kFrameMs = 60;

// The ESP LVGL monochrome port lights a pixel for black in the RGB565 buffer.
void Pill(lv_layer_t* layer, int x, int y, int w, int h, int radius, bool lit = true) {
    lv_draw_fill_dsc_t fill;
    lv_draw_fill_dsc_init(&fill);
    fill.color = lit ? lv_color_black() : lv_color_white();
    fill.radius = radius;
    lv_area_t box = {x - w / 2, y - h / 2, x - w / 2 + w - 1, y - h / 2 + h - 1};
    lv_draw_fill(layer, &fill, &box);
}

void Arc(lv_layer_t* layer, int x, int y, int radius, int width, int start, int end) {
    lv_draw_arc_dsc_t arc;
    lv_draw_arc_dsc_init(&arc);
    arc.center = {x, y};
    arc.radius = radius;
    arc.width = width;
    arc.start_angle = start;
    arc.end_angle = end;
    arc.rounded = true;
    lv_draw_arc(layer, &arc);
}

void Stroke(lv_layer_t* layer, int x, int y, int dx, int dy, int width) {
    lv_draw_line_dsc_t line;
    lv_draw_line_dsc_init(&line);
    line.p1.x = x;
    line.p1.y = y;
    line.p2.x = x + dx;
    line.p2.y = y + dy;
    line.width = width;
    line.round_start = line.round_end = true;
    lv_draw_line(layer, &line);
}

void Blush(lv_layer_t* layer, int x, int y) {
    for (int i = -1; i <= 1; ++i) {
        Stroke(layer, x + i * 5, y + 2, 2, -4, 2);
    }
}

// Mask the upper edge. The sign selects which corner drops toward the lens.
void ShadeLid(lv_layer_t* layer, int x, int top, int width, int slope) {
    lv_draw_triangle_dsc_t mask;
    lv_draw_triangle_dsc_init(&mask);
    mask.color = lv_color_white();
    mask.p[0].x = x - width / 2;
    mask.p[1].x = x + width / 2;
    mask.p[0].y = mask.p[1].y = top;
    mask.p[2].x = x + (slope > 0 ? width / 2 : -width / 2);
    mask.p[2].y = top + std::abs(slope);
    lv_draw_triangle(layer, &mask);
}
}  // namespace

void OledEyes::Attach(lv_obj_t* face) {
    timer_ = lv_timer_create(
        [](lv_timer_t* timer) { static_cast<OledEyes*>(lv_timer_get_user_data(timer))->Tick(); },
        kFrameMs, this);
    if (!timer_) {
        return;
    }
    lv_timer_pause(timer_);
    face_ = face;
    lv_obj_add_event_cb(
        face_,
        [](lv_event_t* e) {
            auto eyes = static_cast<OledEyes*>(lv_event_get_user_data(e));
            eyes->Draw(lv_event_get_layer(e));
        },
        LV_EVENT_DRAW_MAIN, this);
    lv_obj_add_event_cb(
        face_,
        [](lv_event_t* e) {
            auto eyes = static_cast<OledEyes*>(lv_event_get_user_data(e));
            lv_timer_delete(eyes->timer_);
            eyes->timer_ = nullptr;
            eyes->face_ = nullptr;
        },
        LV_EVENT_DELETE, this);
}

void OledEyes::SetStyle(std::string_view name) {
    // Keep the third slot selected for devices upgraded from the old three-face cycle.
    if (name == "Scout") {
        name = "Rivet";
    }
    style_ = Style::Classic;
    for (size_t i = 0; i < std::size(kStyles); ++i) {
        if (name == kStyles[i]) {
            style_ = static_cast<Style>(i);
            break;
        }
    }
    idle_ticks_ = 0;
    pose_.yawn = 0;
    if (face_) {
        lv_obj_invalidate(face_);
    }
}

const char* OledEyes::NextStyle() {
    if (!face_ || mood_ == Mood::Icon) {
        return nullptr;
    }
    const char* name = kStyles[(static_cast<size_t>(style_) + 1) % std::size(kStyles)];
    SetStyle(name);
    return name;
}

bool OledEyes::SetEmotion(std::string_view name) {
    if (!face_) {
        return false;
    }
    if (name == "neutral" || name == "robot_2" || name == "cool" || name == "confident") {
        mood_ = Mood::Normal;
    } else if (name == "happy" || name == "laughing" || name == "funny" || name == "loving" ||
               name == "delicious" || name == "relaxed") {
        mood_ = Mood::Happy;
    } else if (name == "winking" || name == "silly" || name == "kissy") {
        mood_ = Mood::Wink;
    } else if (name == "surprised" || name == "shocked") {
        mood_ = Mood::Surprised;
    } else if (name == "thinking" || name == "confused") {
        mood_ = Mood::Curious;
    } else if (name == "sad" || name == "crying" || name == "embarrassed") {
        mood_ = Mood::Sad;
    } else if (name == "angry") {
        mood_ = Mood::Angry;
    } else if (name == "sleepy") {
        mood_ = Mood::Sleepy;
    } else {
        // Leave system symbols (activation, network errors, OTA) to the original label.
        mood_ = Mood::Icon;
    }

    idle_ticks_ = 0;
    if (mood_ == Mood::Icon || mood_ == Mood::Sleepy) {
        pose_ = {};
        lv_timer_pause(timer_);
    } else {
        lv_timer_resume(timer_);
        Tick();
    }
    lv_obj_invalidate(face_);
    return mood_ != Mood::Icon;
}

OledEyes::Lid OledEyes::AnimateLid(const Lid& current, int side, const Pose& next) const {
    Lid target;
    if (style_ == Style::Rivet) {
        target.slope = 7;
    }
    if (mood_ == Mood::Happy || (mood_ == Mood::Wink && side > 0)) {
        target = {22, 0, 15, 0};
    } else if (mood_ == Mood::Angry) {
        target = {24, -14, 0, 1};
    } else if (mood_ == Mood::Sad) {
        target = {25, 13, 0, -2};
    } else if (mood_ == Mood::Curious) {
        target = side < 0 ? Lid{17, -4, 0, -2} : Lid{32, 0, 0, 3};
    } else if (mood_ == Mood::Surprised) {
        target.height = 36;
    } else if (next.attentive) {
        target.height = 34;
    } else {
        // Lift the leading eye as the pair turns to look at something.
        int lead = side * std::clamp(next.gaze, -5, 5);
        target.height += lead;
        target.rise = lead / 3;
    }

    // Move independently toward each target, including when interrupted mid-expression.
    auto approach = [](int from, int to, int step) {
        return from + std::clamp(to - from, -step, step);
    };
    return {approach(current.height, target.height, 4), approach(current.slope, target.slope, 5),
            approach(current.smile, target.smile, 5), approach(current.rise, target.rise, 1)};
}

void OledEyes::Tick() {
    const auto state = Application::GetInstance().GetDeviceState();
    Pose next;
    next.attentive = state == kDeviceStateListening;
    ticks_ = (ticks_ + 1) % 112;  // Two 56-frame glances and 14 speaking cycles.
    if (--until_blink_ == 0) {
        until_blink_ = lv_rand(42, 85);
    }
    // Half shut, closed, half open. Hold still between glances to avoid OLED transfers.
    if (until_blink_ <= 3) {
        next.blink = until_blink_ == 2 ? 2 : 1;
    }
    if (mood_ == Mood::Curious) {
        next.gaze = 4;
    } else if (!next.attentive) {
        const int phase = ticks_ % 56;
        const int direction = (ticks_ / 56) % 2 ? -1 : 1;
        if (style_ == Style::Pixel) {
            // A quick dart and a smaller correction before settling on the target.
            constexpr int glance[] = {2, 6, 8, 7, 6, 6, 6, 6, 6, 6, 4, 1, -1};
            if (phase >= 12 && phase < 12 + static_cast<int>(std::size(glance))) {
                next.gaze = direction * glance[phase - 12];
            }
        } else {
            next.gaze = direction * std::clamp(std::min(phase - 16, 32 - phase) * 2, 0, 5);
        }
    }
    next.speaking = state == kDeviceStateSpeaking ||
                    (state == kDeviceStateNotifying && !Application::GetInstance().MusicTitle());
    if (next.speaking) {
        constexpr int bounce[] = {0, 1, 2, 2, 1, 0, 0, 0};
        next.lift = bounce[ticks_ % 8];
        if (style_ != Style::Classic) {
            // A speaking gesture driven by device state, independent of the audio queues.
            constexpr int syllables[] = {0, 1, 3, 2, 0, 1, 2, 1, 0, 0, 1, 3, 3, 2, 1, 0};
            next.mouth = syllables[ticks_ % 16];
        }
    }
    if (style_ != Style::Classic && state == kDeviceStateIdle && mood_ == Mood::Normal) {
        // One slow yawn after uninterrupted idle time. Listening immediately cancels it.
        constexpr int period = 30000 / kFrameMs;
        idle_ticks_ = (idle_ticks_ + 1) % period;
        int phase = idle_ticks_ - (period - 32);
        if (phase > 0) {
            next.yawn = std::min({phase, 32 - phase, 10});
            next.gaze = 0;
            next.blink = 0;
        }
    } else {
        idle_ticks_ = 0;
    }
    if (style_ == Style::Rivet || style_ == Style::Pixel) {
        next.left = AnimateLid(pose_.left, -1, next);
        next.right = AnimateLid(pose_.right, 1, next);
    }
    if (next != pose_) {
        pose_ = next;
        lv_obj_invalidate(face_);
    }
}

void OledEyes::Draw(lv_layer_t* layer) const {
    if (mood_ == Mood::Icon) {
        return;
    }
    lv_area_t area;
    lv_obj_get_coords(face_, &area);
    const bool compact = lv_area_get_height(&area) < 40;
    const int cx = area.x1 + lv_area_get_width(&area) / 2 + pose_.gaze;
    const int cy = area.y1 + lv_area_get_height(&area) / 2 - pose_.lift;
    if (style_ == Style::Pip) {
        DrawPip(layer, cx, cy, compact);
        return;
    }
    if (style_ == Style::Rivet || style_ == Style::Pixel) {
        DrawRobot(layer, cx, cy, compact);
        return;
    }

    for (int side : {-1, 1}) {
        const int x = cx + side * (compact ? 20 : 24);
        const int w = compact ? 21 : 28;
        int h = compact ? 22 : 33;
        if (mood_ == Mood::Sleepy) {
            Pill(layer, x, cy - 2, w, 16, 8);
            Pill(layer, x, cy - 6, w + 2, 16, 8, false);
            continue;
        }
        if (pose_.blink == 2) {
            Pill(layer, x, cy + 2, w, 3, 2);
            continue;
        }
        if (mood_ == Mood::Happy || (mood_ == Mood::Wink && side == 1)) {
            // Cut a smaller arch out of the eye, then trim the bottom edge.
            Pill(layer, x, cy + 2, w, w, w / 2);
            Pill(layer, x, cy + 6, w - 8, w - 5, w / 2, false);
            Pill(layer, x, cy + 5 + w / 4, w, w / 2 + 2, 0, false);
            continue;
        }
        if (mood_ == Mood::Curious && side == -1) {
            h = h * 2 / 3;
        } else if (pose_.attentive || mood_ == Mood::Surprised) {
            h += 4;
        }
        if (pose_.blink == 1) {
            Pill(layer, x, cy, w, h / 2, w / 2);
            Pill(layer, x + pose_.gaze / 2, cy, w * 2 / 3, h / 2 - 4, w / 2, false);
            continue;
        }
        Pill(layer, x, cy, w, h, w / 2);
        if (mood_ == Mood::Angry || mood_ == Mood::Sad) {
            int tilt = mood_ == Mood::Angry ? -side : side;
            for (int i = 0; i < 4; ++i) {
                int cut = h * (i + 1) / 10;
                Pill(layer, x + tilt * (2 * i - 3) * w / 8, cy - h / 2 + cut / 2, w / 4 + 2, cut, 0,
                     false);
            }
        }
        int pupil = mood_ == Mood::Surprised ? 8 : (compact ? 14 : 19);
        pupil = std::min(pupil, h - 4);
        int px = x + pose_.gaze / 2;
        int py = cy + (mood_ == Mood::Sad ? 2 : 0);
        Pill(layer, px, py, pupil, pupil, pupil / 2, false);
        if (pupil >= 10) {
            Pill(layer, px - pupil / 5, py - pupil / 5, pupil / 3, pupil / 3, 4);
            Pill(layer, px + pupil / 5, py + pupil / 5, 2, 2, 1);
        }
    }
}

void OledEyes::DrawPip(lv_layer_t* layer, int cx, int cy, bool compact) const {
    const bool dozing = mood_ == Mood::Sleepy || pose_.yawn >= 6;
    const int eye_y = cy - (compact ? 3 : 5);
    const int tilt = mood_ == Mood::Curious ? (compact ? 1 : 3) : 0;
    for (int side : {-1, 1}) {
        const int x = cx + side * (compact ? 23 : 28);
        const int y = eye_y - side * tilt;
        int w = compact ? 11 : 15;
        int h = compact ? 14 : 21;
        if (dozing) {
            Arc(layer, x, y - (compact ? 4 : 6), compact ? 8 : 11, 3, 30, 150);
        } else if (pose_.blink == 2) {
            Pill(layer, x, y, w, 3, 2);
        } else if (mood_ == Mood::Happy || (mood_ == Mood::Wink && side == 1)) {
            Arc(layer, x, y + (compact ? 4 : 6), compact ? 8 : 11, compact ? 3 : 4, 200, 340);
        } else if (mood_ == Mood::Sad || mood_ == Mood::Angry) {
            const int slope = mood_ == Mood::Sad ? side : -side;
            Stroke(layer, x - w / 2, y - slope * 3, w, slope * 6, compact ? 4 : 6);
        } else {
            if (pose_.attentive || mood_ == Mood::Surprised) {
                h += compact ? 2 : 4;
            }
            if (mood_ == Mood::Surprised) {
                w += 4;
            }
            if ((mood_ == Mood::Curious && side == -1) || pose_.blink == 1) {
                h /= 2;
            }
            h -= h * pose_.yawn / 8;
            Pill(layer, x, y, w, h, w / 2);
        }

        if (!dozing && mood_ != Mood::Angry && mood_ != Mood::Sad) {
            Blush(layer, cx + side * (compact ? 30 : 36), cy + (compact ? 10 : 14));
        }
    }
    DrawMouth(layer, cx, cy + (compact ? 6 : 9), compact);
}

void OledEyes::DrawRobot(lv_layer_t* layer, int cx, int cy, bool compact) const {
    const bool rivet = style_ == Style::Rivet;
    const bool asleep = mood_ == Mood::Sleepy || pose_.yawn >= 6;
    auto scale = [compact](int px) { return compact ? px * 2 / 3 : px; };
    const int spacing = rivet ? (compact ? 25 : 29) : (compact ? 21 : 24);
    const int w = rivet ? (compact ? 32 : 40) : (compact ? 21 : 27);
    const int center_y = cy - scale(rivet ? 4 : 2);

    for (int side : {-1, 1}) {
        const auto& lid = side < 0 ? pose_.left : pose_.right;
        const int x = cx + side * spacing;
        const int y = center_y - scale(lid.rise);
        if (asleep) {
            Arc(layer, x, y - scale(8), scale(15), compact ? 3 : 4, 28, 152);
            continue;
        }
        int h = scale(lid.height - (rivet ? 4 : 0));
        h -= h * pose_.yawn / 8;
        if (pose_.blink) {
            h = pose_.blink == 2 ? 3 : h / 2;
        }
        const int top = y - h / 2;
        const int radius = rivet ? scale(10) : scale(7);
        Pill(layer, x, y, w, h, radius);

        if (rivet) {
            // Independent pivots and a tracking optical aperture inside each luminous pod.
            Pill(layer, x + side * (w / 2 + 4), y, 4, scale(10), 2);
            if (h >= 8 && lid.smile < 8) {
                const int lens = scale(mood_ == Mood::Surprised ? 14 : 19);
                const int aperture = std::min(h - 6, lens);
                const int px = x + scale(pose_.gaze) - side;
                const int py = y + scale(2);
                Pill(layer, px, py, lens + 3, aperture, lens / 2, false);
                if (aperture >= 9) {
                    Pill(layer, px - lens / 5, py - aperture / 5, lens / 3, lens / 3, 3);
                }
            }
        }
        if (h > 5) {
            const int slope = scale(lid.slope);
            if (slope != 0) {
                ShadeLid(layer, x, top, w + 2, side * std::clamp(slope, 5 - h, h - 5));
            }
            if (lid.smile) {
                const int r = w / 2 + 2;
                Pill(layer, x, top + h + r - std::min(h - 5, scale(lid.smile)), 2 * r, 2 * r, r,
                     false);
            }
        }
        if (mood_ == Mood::Happy || mood_ == Mood::Wink) {
            if (rivet) {
                Blush(layer, x + side * 5, cy + scale(18));
            } else {
                Blush(layer, x + side * (w / 2 + 9), cy + scale(12));
            }
        }
    }
    if (rivet || pose_.speaking || pose_.yawn || mood_ == Mood::Surprised) {
        DrawMouth(layer, cx, cy + scale(14), compact);
    }
}

void OledEyes::DrawMouth(lv_layer_t* layer, int cx, int mouth_y, bool compact) const {
    const bool happy = mood_ == Mood::Happy || mood_ == Mood::Wink;
    const bool dozing = mood_ == Mood::Sleepy || pose_.yawn >= 6;
    if (pose_.yawn || pose_.mouth || mood_ == Mood::Surprised) {
        const int opening = pose_.yawn ? pose_.yawn : 2 + pose_.mouth * 2;
        const int h = 4 + (compact ? (opening + 1) / 2 : opening);
        const int w = pose_.yawn || mood_ == Mood::Surprised ? h : (compact ? 12 : 16);
        Pill(layer, cx, mouth_y, w, h, h / 2);
        Pill(layer, cx, mouth_y, w - 4, h - 4, h / 2, false);
    } else if (mood_ == Mood::Sad || mood_ == Mood::Angry) {
        Arc(layer, cx, mouth_y + 6, 8, 3, 215, 325);
    } else if (style_ != Style::Pip || happy || dozing) {
        Arc(layer, cx, mouth_y - (compact ? 4 : 6), compact ? 7 : 10, 3, 25, 155);
    } else {
        // Two adjoining curves give Pip a little cat smile.
        const int r = compact ? 5 : 7;
        for (int side : {-1, 1}) {
            Arc(layer, cx + side * (r - 1), mouth_y - r / 2, r, 3, 10, 170);
        }
    }
}
