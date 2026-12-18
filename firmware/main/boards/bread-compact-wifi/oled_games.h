#pragma once

#include "display/display.h"
#include "mcp_server.h"
#include "mini_battle.h"
#include "snake.h"
#include "tower_climb.h"

#include <memory>
#include <string_view>

// Board-local game and controls. The main task owns all mutable state.
class OledGames {
public:
    using Direction = GameRules::Direction;
    void Register(Display* display);
    void Turn(Direction direction);
    void Release(Direction direction);
    bool Action();
    bool ExitIfVisible();

private:
    struct Entry {
        GameRules& game;
        const char* name;
        const char* settings;
        const char* asset;
        const char* title;
    };
    Snake snake_;
    TowerClimb tower_;
    MiniBattle battle_;
    Entry snake_entry_{snake_, "Snake", "snake", "sword.ogg", "SWORD"};
    Entry tower_entry_{tower_, "Tower Climb", "tower_climb", "ever_higher.ogg", "Ever Higher"};
    Entry battle_entry_{battle_, "Mini Battle", "mini_battle", "from_now_on.ogg", "From Now On"};
    Entry* active_ = nullptr;

    Display* display_ = nullptr;
    esp_timer_handle_t timer_ = nullptr;
    lv_obj_t* overlay_ = nullptr;
    lv_image_dsc_t image_{};
    std::unique_ptr<uint16_t[]> pixels_;
    int best_ = 0;
    unsigned frame_ = 0;
    bool visible_ = false;
    bool with_music_ = false;
    const char* playing_ = nullptr;
    int music_retries_ = 0;

    static std::string_view Song(const Entry& entry);
    static ToolResult PlaySong(const Entry& entry);
    ToolResult Command(Entry& entry, const PropertyList& args);
    bool Show();
    void Draw();
    void Exit();
    void SaveBest();
    void StartMusic(int retries = 2);
    void StopMusic();
    void Arm(int delay_ms);
    void Tick();
};
