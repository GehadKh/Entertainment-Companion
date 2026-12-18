"""Exercise the real media interrupt, state transitions and decoder queue on the host."""

import os
import shlex
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

from test_startup_wake_word_hint import definition


MAIN = Path(__file__).resolve().parents[2] / "main"


class PlaybackInterruptionTests(unittest.TestCase):
    def test_return_to_chat(self):
        compiler = shlex.split(os.environ.get("CXX", "c++"))
        if not compiler or shutil.which(compiler[0]) is None:
            self.skipTest("requires a host C++17 compiler")
        application = (MAIN / "application.cc").read_text()
        service = (MAIN / "audio/audio_service.cc").read_text()
        methods = "\n".join(definition(application, name).replace("Application::", "") for name in (
            "bool Application::PlayLocalAudio", "bool Application::StopLocalAudio",
            "bool Application::StartNotification",
            "void Application::StopNotification", "void Application::HandleNotificationFinished",
            "void Application::HandleToggleChatEvent", "void Application::HandleStartListeningEvent",
            "void Application::HandleWakeWordDetectedEvent", "void Application::BeginWakeWordInvoke",
            "void Application::ContinueWakeWordInvoke", "void Application::ContinueOpenAudioChannel",
            "void Application::SetListeningMode", "void Application::HandleStateChangedEvent",
            "void Application::StartListeningAudio", "void Application::ConfigureWakeWordForListening",
        ))
        queue = "\n".join(definition(service, name).replace("AudioService::", "") for name in (
            "void AudioService::ResetDecoder", "bool AudioService::PushPacketToDecodeQueue",
        ))
        closed = definition(application, "protocol_->OnAudioChannelClosed")
        driver = r'''
#include <cassert>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <memory>
#include <string>
#include <string_view>
#include "device_state_machine.h"
#include "esp_log.h"

#define CONFIG_SEND_WAKE_WORD_DATA 1
#define CONFIG_WAKE_WORD_DETECTION_IN_LISTENING 1
constexpr int MAX_DECODE_PACKETS_IN_QUEUE = 2;
enum class PowerSaveLevel { LOW_POWER, PERFORMANCE };
enum ListeningMode { kListeningModeAutoStop, kListeningModeManualStop, kListeningModeRealtime };
enum { kAbortReasonWakeWordDetected, kAbortReasonNone };
namespace Lang {
namespace Sounds { constexpr int OGG_POPUP = 1; }
namespace Strings {
    enum { STANDBY, CONNECTING, LISTENING };
    constexpr const char* SPEAKING = "speaking";
}
}
struct Board {
    static Board& GetInstance() { static Board board; return board; }
    PowerSaveLevel power = PowerSaveLevel::LOW_POWER;
    void SetPowerSaveLevel(PowerSaveLevel level) { power = level; }
    Board* GetDisplay() { return this; }
    Board* GetLed() { return this; }
    void OnStateChanged() {}
    void SetStatus(int) {}
    void SetStatus(const char*) {}
    void SetEmotion(const char*) {}
    void SetChatMessage(const char*, const char*) {}
    void ClearChatMessages() {}
};
struct Protocol {
    bool open = true;
    int starts = 0, wakes = 0, opens = 0;
    std::function<void()> closed;
    void OnAudioChannelClosed(std::function<void()> cb) { closed = cb; }
    bool IsAudioChannelOpened() { return open; }
    bool OpenAudioChannel() { ++opens; return open = true; }
    void CloseAudioChannel() { open = false; closed(); }
    void SendWakeWordDetected(const std::string&) { ++wakes; }
    void SendAudio(int) {}
    void SendStartListening(ListeningMode) {
        assert(Board::GetInstance().power == PowerSaveLevel::PERFORMANCE);
        ++starts;
    }
};
struct AudioStreamPacket { uint32_t playback_id = 0; };
struct AudioService {
    bool wake = false, voice = true, released = false;
    void EnableWakeWordDetection(bool enable) { wake = enable; }
    void EnableVoiceProcessing(bool enable) { voice = enable; }
    void ReleaseWakeWordResources() { released = true; }
    bool IsAfeWakeWord() { return true; }
    bool IsWakeWordRunning() { return wake; }
    bool IsAudioProcessorRunning() { return voice; }
    bool IsPlaybackIdle() { return audio_decode_queue_.empty(); }
    void EncodeWakeWord() {}
    std::string GetLastWakeWord() { return "wake"; }
    int PopPacketFromSendQueue() { return 0; }
    int PopWakeWordPacket() { return 0; }
    void PlaySound(int) {}
    void EnableAudioTesting(bool) {}
    std::atomic<bool> service_stopped_{false};
    std::mutex audio_queue_mutex_, decoder_mutex_;
    std::condition_variable audio_queue_cv_;
    std::deque<std::unique_ptr<AudioStreamPacket>> audio_decode_queue_;
    std::deque<int> timestamp_queue_, audio_playback_queue_, audio_testing_queue_;
    uint32_t playback_generation_ = 0, active_playback_id_ = 0;
    bool playback_drained_notified_ = true;
    void* opus_decoder_ = nullptr;
    void esp_opus_dec_reset(void*) {}
    struct { std::function<void()> on_playback_drained; } callbacks_;
    bool MarkPlaybackDrainedLocked() { return false; }
    QUEUE_METHODS
    bool Push(uint32_t id) {
        return PushPacketToDecodeQueue(std::make_unique<AudioStreamPacket>(AudioStreamPacket{id}), false);
    }
};
struct NotifySubtitle {};
struct LocalAudioOptions { const char* music_title = nullptr; bool repeat = false; };
struct Player {
    bool active = false;
    const char* source = nullptr;
    LocalAudioOptions options;
    void Stop() { active = false; }
    bool IsBusy() { return active; }
    template <typename A, typename B>
    bool Start(std::string, std::vector<NotifySubtitle>, uint32_t, A, B,
               std::string_view ogg, LocalAudioOptions opts) {
        source = ogg.data();
        options = opts;
        return active = true;
    }
};
struct Application {
    Protocol* protocol_;
    AudioService audio_service_;
    Player notify_player_;
    DeviceStateMachine state_machine_;
    uint32_t notification_playback_id_ = 0;
    int clock_ticks_ = 0;
    bool pending_listening_start_ = false, play_popup_on_listening_ = false;
    ListeningMode listening_mode_ = kListeningModeAutoStop;
    std::string last_error_message_;
    bool LocalPlaybackPositionMs(const char* source = nullptr) {
        return notify_player_.active && (!source || notify_player_.source == source);
    }
    const char* MusicTitle() { return notify_player_.options.music_title; }
    DeviceState GetDeviceState() { return state_machine_.GetState(); }
    bool SetDeviceState(DeviceState s) { return state_machine_.TransitionTo(s); }
    void AbortSpeaking(int) {}
    ListeningMode GetDefaultListeningMode() { return kListeningModeAutoStop; }
    std::deque<std::function<void()>> tasks;
    void Schedule(std::function<void()> f) { tasks.push_back(f); }
    void Drain() {
        while (!tasks.empty()) { auto f = tasks.front(); tasks.pop_front(); f(); }
        HandleStateChangedEvent();
    }
    void Start() {
        auto& board = Board::GetInstance();
        CLOSE_CALLBACK);
        for (auto state : {kDeviceStateStarting, kDeviceStateActivating, kDeviceStateIdle,
                           kDeviceStateListening}) assert(SetDeviceState(state));
        assert(PlayLocalAudio("clip", {}));
        Drain();
        assert(GetDeviceState() == kDeviceStateNotifying && notify_player_.active);
        assert(!audio_service_.voice && audio_service_.wake && !audio_service_.released);
        assert(audio_service_.Push(notification_playback_id_));
    }
    APP_METHODS
};

int main() {
    for (bool connected : {true, false}) {
        for (int command = 0; command < 3; ++command) {
            Protocol channel;
            Application app{&channel};
            app.Start();
            if (!connected) channel.CloseAudioChannel();  // Old close could outlive the clip.
            if (command == 0) app.HandleToggleChatEvent();
            if (command == 1) app.HandleStartListeningEvent();
            if (command == 2) {
                app.audio_service_.wake = false;  // WakeNet disarms itself when it fires.
                app.HandleWakeWordDetectedEvent();
            }
            app.Drain();
            assert(!app.notify_player_.active && app.GetDeviceState() == kDeviceStateListening);
            assert(channel.wakes == (command == 2) && channel.starts == 1);
            assert(channel.opens == !connected);
            assert(app.audio_service_.voice && app.audio_service_.wake);
            assert(app.audio_service_.IsPlaybackIdle());
            assert(!app.audio_service_.Push(app.notification_playback_id_));
            assert(app.audio_service_.Push(0));  // New speech is admitted.
            app.HandleNotificationFinished(app.notification_playback_id_, true);
            assert(app.GetDeviceState() == kDeviceStateListening);
            channel.CloseAudioChannel();
            app.Drain();
            assert(app.GetDeviceState() == kDeviceStateIdle);
            assert(Board::GetInstance().power == PowerSaveLevel::LOW_POWER);
        }
    }
    Protocol channel;
    Application app{&channel};
    app.Start();
    channel.CloseAudioChannel();
    app.HandleNotificationFinished(app.notification_playback_id_, true);
    app.Drain();
    assert(app.GetDeviceState() == kDeviceStateIdle && app.audio_service_.wake);
    assert(Board::GetInstance().power == PowerSaveLevel::LOW_POWER);
    const char* track = "song";
    assert(app.PlayLocalAudio(track, {"Music", true}));
    app.Drain();
    assert(app.notify_player_.options.repeat && app.MusicTitle());
    assert(!app.StopLocalAudio("other song") && app.LocalPlaybackPositionMs());
    assert(app.StopLocalAudio(track) && !app.LocalPlaybackPositionMs());
    assert(app.PlayLocalAudio("clip", {}));
    app.protocol_ = nullptr;
    app.HandleWakeWordDetectedEvent();
    app.Drain();
    assert(!app.notify_player_.active && app.GetDeviceState() == kDeviceStateIdle);
}
'''
        driver = driver.replace("CLOSE_CALLBACK", closed).replace("APP_METHODS", methods)
        driver = driver.replace("QUEUE_METHODS", queue.replace("ResetDecoder(uint32_t playback_id)",
                                                              "ResetDecoder(uint32_t playback_id = 0)"))
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp)
            (path / "esp_log.h").write_text(
                "\n".join(f"#define ESP_LOG{level}(...) ((void)0)" for level in "EWI"))
            program = path / "interrupt"
            subprocess.run(compiler + ["-std=c++17", "-pthread", f"-I{path}", f"-I{MAIN}",
                            str(MAIN / "device_state_machine.cc"), "-x", "c++", "-", "-o", program],
                           input=driver, text=True, check=True)
            subprocess.run([program], check=True, timeout=10, cwd=path)
