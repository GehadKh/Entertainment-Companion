#include "sdkconfig.h"

#ifdef CONFIG_OLED_SSD1306_128X64
#include "oled_games.h"

#include <esp_random.h>
#include <algorithm>
#include <new>

#include "application.h"
#include "assets.h"
#include "settings.h"

namespace {
constexpr char kTag[] = "OledGames";
constexpr char kScoreKey[] = "best";
constexpr int kWidth = 128;
constexpr int kHeight = 64;

}  // namespace

std::string_view OledGames::Song(const Entry& entry) {
    void* data = nullptr;
    size_t size = 0;
    if (Assets::GetInstance().GetAssetData(entry.asset, data, size) && data && size) {
        return {static_cast<const char*>(data), size};
    }
    return {};
}

ToolResult OledGames::PlaySong(const Entry& entry) {
    auto song = Song(entry);
    if (song.empty()) {
        return std::unexpected(std::string(entry.title) +
                               " is missing. Flash the full project with assets.");
    }
    if (!Application::GetInstance().PlayLocalAudio(song, {.music_title = entry.title})) {
        return std::unexpected("The audio player is busy.");
    }
    return true;
}

void OledGames::Register(Display* display) {
    auto& server = McpServer::GetInstance();
#ifdef HAVE_SWORD_TRACK
    server.AddTool(
        "self.media.play_sword",
        "Play the instrumental song SWORD by Toby Fox once without a game. For playing the "
        "Snake game instead use self.game.snake.",
        PropertyList(), [this](const PropertyList&) { return PlaySong(snake_entry_); });
#endif
#ifdef HAVE_EVER_HIGHER_TRACK
    server.AddTool("self.media.play_ever_higher",
                   "Play the instrumental song Ever Higher by Toby Fox once on its own. "
                   "For the climbing game use self.game.tower_climb.",
                   PropertyList(), [this](const PropertyList&) { return PlaySong(tower_entry_); });
#endif
#ifdef HAVE_FROM_NOW_ON_TRACK
    server.AddTool(
        "self.media.play_from_now_on",
        "Play the instrumental song From Now On (Battle 2) by Toby Fox once without a game. "
        "Use for 'play From Now On' or 'play the song Battle 2'. For the game use "
        "self.game.mini_battle.",
        PropertyList(), [this](const PropertyList&) { return PlaySong(battle_entry_); });
#endif
    if (!display || display->width() != kWidth || display->height() != kHeight) {
        return;
    }
    display_ = display;
    const esp_timer_create_args_t args = {
        .callback =
            [](void* arg) {
                auto* game = static_cast<OledGames*>(arg);
                Application::GetInstance().Schedule([game]() { game->Tick(); });
            },
        .arg = this,
        .name = "oled_games",
    };
    if (esp_timer_create(&args, &timer_) != ESP_OK) {
        ESP_LOGE(kTag, "Cannot create game timer");
        return;
    }
    const PropertyList options(
        {Property("action", kPropertyTypeString, std::string("start")).SetMaxLength(12),
         Property("music", kPropertyTypeBoolean, true)});
    server.AddTool("self.game.snake",
                   "Launch Snake on the robot when asked 'I wanna play a snake game', 'play Snake' "
                   "or similar. Actions: start (default), pause, resume, restart, exit, status. "
                   "Start opens the game with music unless music=false. Press any arrow to move. "
                   "No spoken introduction needed.",
                   options,
                   [this](const PropertyList& args) { return Command(snake_entry_, args); });
    server.AddTool(
        "self.game.tower_climb",
        "Launch Tower Climb for 'I wanna play the climbing tower game', 'play Tower Climb', "
        "or 'play the climbing game'. Actions: start (default), pause, resume, "
        "restart, exit, status. Ever Higher loops unless music=false. Hold Up to climb. "
        "No spoken introduction needed.",
        options, [this](const PropertyList& args) { return Command(tower_entry_, args); });
    server.AddTool(
        "self.game.mini_battle",
        "Launch Mini Battle for 'I wanna play the mini battle game', 'play the battle game' "
        "or 'play Mini Battle'. Actions: start (default), pause, resume, restart, exit, status. "
        "From Now On loops unless music=false. Arrows move the hero. Knives fire automatically. "
        "No spoken introduction needed.",
        options, [this](const PropertyList& args) { return Command(battle_entry_, args); });
}

ToolResult OledGames::Command(Entry& entry, const PropertyList& args) {
    const auto action = args["action"].value<std::string>();
    const bool current = active_ == &entry;
    const std::string name(entry.name);
    if (action == "exit" || action == "stop") {
        if (current) {
            Exit();
        }
        return true;
    }
    if (action == "status") {
        const int best = current ? std::max(best_, entry.game.score())
                                 : Settings(entry.settings).GetInt(kScoreKey);
        std::string score =
            current ? "Score " + std::to_string(entry.game.score()) : name + " closed";
        if (current && &entry == &tower_entry_) {
            score += " meters, lives " + std::to_string(tower_.lives());
        } else if (current && &entry == &battle_entry_) {
            score += ", lives " + std::to_string(battle_.lives()) + ", wave " +
                     std::to_string(battle_.wave());
        }
        return score + ", best " + std::to_string(best);
    }
    const bool start = action == "start" || action == "restart";
    if (!start && !current) {
        return std::unexpected(name + " is closed. Ask to play " + name + " first.");
    }
    if (action == "pause") {
        entry.game.Pause();
        if (visible_) {
            Draw();
        }
        return true;
    }
    if (!start && action != "resume") {
        return std::unexpected("Use start, pause, resume, restart, exit or status.");
    }
    if (!start && (entry.game.phase() == GameRules::Phase::Lost ||
                   entry.game.phase() == GameRules::Phase::Won)) {
        return std::unexpected("Round finished. Ask to restart " + name + ".");
    }
    auto& app = Application::GetInstance();
    if (app.GetDeviceState() == kDeviceStateNotifying &&
        (!playing_ || !app.LocalPlaybackPositionMs(playing_))) {
        return std::unexpected("Stop current playback before starting " + name + ".");
    }
    if (!overlay_ && !Show()) {
        return std::unexpected(name + " needs the 128x64 display.");
    }
    if (start) {
        if (active_) {
            SaveBest();
        }
        with_music_ = args["music"].value<bool>();
        if (!current || !with_music_) {
            StopMusic();
        }
        active_ = &entry;
        best_ = Settings(entry.settings).GetInt(kScoreKey);
        entry.game.Reset();
        frame_ = 0;
    } else {
        entry.game.Resume();
    }
    StartMusic();
    Draw();
    Arm(entry.game.interval_ms());
    ESP_LOGI(kTag, "%s %s, music %s", entry.name, action.c_str(), playing_ ? "on" : "off");
    return (playing_ || music_retries_) ? name + " with " + entry.title + "."
                                        : name + " without music.";
}

bool OledGames::Show() {
    if (!display_->IsSetupUICalled()) {
        return false;
    }
    auto buffer = std::unique_ptr<uint16_t[]>(new (std::nothrow) uint16_t[kWidth * kHeight]());
    if (!buffer) {
        return false;
    }
    DisplayLockGuard lock(display_);
    if (!lock || !lv_screen_active()) {
        return false;
    }
    overlay_ = lv_image_create(lv_screen_active());
    if (!overlay_) {
        return false;
    }
    pixels_ = std::move(buffer);
    image_.header.magic = LV_IMAGE_HEADER_MAGIC;
    image_.header.cf = LV_COLOR_FORMAT_RGB565;
    image_.header.w = kWidth;
    image_.header.h = kHeight;
    image_.header.stride = kWidth * sizeof(uint16_t);
    image_.data_size = kHeight * image_.header.stride;
    image_.data = reinterpret_cast<const uint8_t*>(pixels_.get());
    lv_image_set_src(overlay_, &image_);
    lv_obj_center(overlay_);
    lv_obj_add_flag(overlay_, LV_OBJ_FLAG_HIDDEN);
    return true;
}

void OledGames::Draw() {
    DisplayLockGuard lock(display_);
    if (!lock) {
        return;
    }
    if (active_ == &battle_entry_) {
        DrawBattle(pixels_.get(), battle_, best_, playing_ != nullptr, frame_++);
    } else if (active_ == &tower_entry_) {
        DrawTower(pixels_.get(), tower_, best_, playing_ != nullptr, frame_++);
    } else {
        DrawSnake(pixels_.get(), snake_, best_, playing_ != nullptr, frame_++);
    }
    lv_obj_remove_flag(overlay_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_invalidate(overlay_);
    visible_ = true;
}

void OledGames::SaveBest() {
    if (active_->game.score() > best_) {
        best_ = active_->game.score();
        Settings(active_->settings, true).SetInt(kScoreKey, best_);
    }
}

void OledGames::StartMusic(int retries) {
    auto& app = Application::GetInstance();
    if (playing_ && app.LocalPlaybackPositionMs(playing_)) {
        return;
    }
    playing_ = nullptr;
    music_retries_ = 0;
    if (with_music_) {
        auto song = Song(*active_);
        if (!song.empty() &&
            app.PlayLocalAudio(song, {.music_title = active_->title, .repeat = true})) {
            playing_ = song.data();
            return;
        }
        // A just-cancelled track may still be winding down on the audio task.
        // Retry on later frames without blocking input or interrupting chat.
        if (!song.empty() && retries > 0) {
            music_retries_ = retries;
        } else {
            ESP_LOGW(kTag, "Track unavailable, playing silently");
        }
    }
    // A silent game still releases the microphone from the chat that launched it.
    const auto state = app.GetDeviceState();
    if (state == kDeviceStateListening || state == kDeviceStateSpeaking) {
        if (app.SetDeviceState(kDeviceStateIdle)) {
            app.GetAudioService().ResetDecoder();
        }
    }
}

void OledGames::StopMusic() {
    music_retries_ = 0;
    if (playing_) {
        Application::GetInstance().StopLocalAudio(playing_);
        playing_ = nullptr;
    }
}

void OledGames::Turn(Direction direction) {
    if (!visible_) {
        return;
    }
    const bool ready = active_->game.phase() == GameRules::Phase::Ready;
    active_->game.Turn(direction);
    if (ready) {
        // A wake word on the title screen may have stopped the track.
        if (with_music_ && !playing_) {
            StartMusic();
        }
        Draw();
        Arm(active_->game.interval_ms());
    }
}

void OledGames::Release(Direction direction) {
    if (active_) {
        active_->game.Release(direction);
    }
}

bool OledGames::Action() {
    if (!visible_) {
        return false;
    }
    switch (active_->game.phase()) {
        case GameRules::Phase::Ready:
            if (active_ == &tower_entry_) {
                Turn(Direction::Up);
                Release(Direction::Up);
            } else {
                Turn(Direction::Right);
                Release(Direction::Right);
            }
            return true;
        case GameRules::Phase::Running:
            active_->game.Pause();
            break;
        case GameRules::Phase::Paused:
            active_->game.Resume();
            StartMusic();
            break;
        case GameRules::Phase::Lost:
        case GameRules::Phase::Won:
            active_->game.Reset();
            StartMusic();
            break;
    }
    Draw();
    Arm(active_->game.interval_ms());
    return true;
}

bool OledGames::ExitIfVisible() {
    if (!visible_) {
        return false;
    }
    Exit();
    return true;
}

void OledGames::Exit() {
    if (!overlay_) {
        return;
    }
    esp_timer_stop(timer_);
    StopMusic();
    SaveBest();
    DisplayLockGuard lock(display_);
    if (lock) {
        lv_obj_delete(overlay_);
        overlay_ = nullptr;
        active_ = nullptr;
        pixels_.reset();
        visible_ = false;
    }
}

void OledGames::Arm(int delay_ms) {
    // One shot, rearmed on the main task. A slow display never queues extra moves.
    esp_timer_stop(timer_);
    if (esp_timer_start_once(timer_, delay_ms * 1000LL) != ESP_OK) {
        ESP_LOGE(kTag, "Unable to schedule move");
        Exit();
    }
}

void OledGames::Tick() {
    uint64_t alarm = 0;
    if (!overlay_ || esp_timer_get_expiry_time(timer_, &alarm) != ESP_OK || alarm) {
        return;
    }
    auto& app = Application::GetInstance();
    const bool interrupted = playing_ && !app.LocalPlaybackPositionMs(playing_);
    if (interrupted) {
        playing_ = nullptr;
        active_->game.Pause();
    }
    // Let chat, system dialogs and other media have the screen until idle.
    if (!playing_ && app.GetDeviceState() != kDeviceStateIdle) {
        music_retries_ = 0;
        active_->game.Pause();
        if (visible_) {
            DisplayLockGuard lock(display_);
            if (lock) {
                lv_obj_add_flag(overlay_, LV_OBJ_FLAG_HIDDEN);
                visible_ = false;
            }
        }
        Arm(180);
        return;
    }
    if (music_retries_) {
        StartMusic(music_retries_ - 1);
    }
    if (active_->game.phase() == GameRules::Phase::Running) {
        active_->game.Step(esp_random());
        if (active_->game.phase() != GameRules::Phase::Running) {
            StopMusic();
            SaveBest();
        }
        Draw();
    } else if (!visible_ || interrupted || active_->game.phase() == GameRules::Phase::Ready) {
        Draw();
    }
    Arm(active_->game.phase() == GameRules::Phase::Running ? active_->game.interval_ms() : 200);
}
#endif
