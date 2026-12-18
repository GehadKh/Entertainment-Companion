#ifndef __LAMP_CONTROLLER_H__
#define __LAMP_CONTROLLER_H__

#include <driver/gpio.h>
#include <esp_log.h>
#include <esp_timer.h>

#include "application.h"
#include "mcp_server.h"

class LampController {
public:
    enum class Type { Lamp, Led };

    explicit LampController(gpio_num_t gpio_num, Type type = Type::Lamp) : gpio_num_(gpio_num) {
        if (gpio_num_ == GPIO_NUM_NC) {
            return;
        }

        gpio_config_t config = {
            .pin_bit_mask = (1ULL << gpio_num_),
            .mode = GPIO_MODE_OUTPUT,
            .pull_up_en = GPIO_PULLUP_DISABLE,
            .pull_down_en = GPIO_PULLDOWN_DISABLE,
            .intr_type = GPIO_INTR_DISABLE,
        };
        ESP_ERROR_CHECK(gpio_config(&config));
        Write(false);

        const bool led = type == Type::Led;
        auto& mcp_server = McpServer::GetInstance();
        mcp_server.AddTool("self.lamp.get_state",
                           led ? "Check if the external LED is on, off or blinking"
                               : "Get the power state of the lamp",
                           PropertyList(), [this](const PropertyList&) -> ReturnValue {
                               if (flashes_left_ != 0) {
                                   return "{\"power\": true, \"blinking\": true}";
                               }
                               return power_ ? "{\"power\": true}" : "{\"power\": false}";
                           });

        mcp_server.AddTool("self.lamp.turn_on",
                           led ? "Turn on the external LED and keep it steady" : "Turn on the lamp",
                           PropertyList(), [this](const PropertyList&) -> ReturnValue {
                               SetSteady(true);
                               return true;
                           });

        mcp_server.AddTool("self.lamp.turn_off",
                           led ? "Turn off the external LED or stop blinking" : "Turn off the lamp",
                           PropertyList(), [this](const PropertyList&) -> ReturnValue {
                               SetSteady(false);
                               return true;
                           });

        // Only boards with a discrete LED opt in. A lamp may be switched by a relay.
        if (led) {
            RegisterBlinkTool();
        }
    }

private:
    gpio_num_t gpio_num_;
    bool power_ = false;
    esp_timer_handle_t timer_ = nullptr;
    int flashes_left_ = 0;  // -1 for continuous blinking.
    int interval_ms_ = 0;

    void Write(bool on) {
        gpio_set_level(gpio_num_, on);
        power_ = on;
    }

    void SetSteady(bool on) {
        if (flashes_left_ != 0) {
            esp_timer_stop(timer_);
        }
        flashes_left_ = 0;
        Write(on);
    }

    bool ArmTimer() {
        if (esp_timer_start_once(timer_, interval_ms_ * 1000LL) == ESP_OK) {
            return true;
        }
        SetSteady(false);
        ESP_LOGW("Lamp", "Could not schedule LED blink");
        return false;
    }

    void Tick() {
        // An armed one-shot belongs to a newer command. Check the alarm itself because
        // esp_timer_is_active also counts a callback still returning on the other core.
        uint64_t alarm_us = 0;
        if (flashes_left_ == 0 || esp_timer_get_expiry_time(timer_, &alarm_us) != ESP_OK ||
            alarm_us != 0) {
            return;
        }
        Write(!power_);
        if (!power_ && flashes_left_ > 0 && --flashes_left_ == 0) {
            return;
        }
        ArmTimer();
    }

    void RegisterBlinkTool() {
        // Re-arm only after the main task handles each edge, so callbacks cannot pile up.
        const esp_timer_create_args_t args = {
            .callback =
                [](void* arg) {
                    auto* self = static_cast<LampController*>(arg);
                    Application::GetInstance().Schedule([self]() { self->Tick(); });
                },
            .arg = this,
            .name = "lamp_blink",
        };
        if (esp_timer_create(&args, &timer_) != ESP_OK) {
            ESP_LOGW("Lamp", "Blink timer unavailable, keeping on/off control");
            return;
        }
        McpServer::GetInstance().AddTool(
            "self.lamp.blink",
            "Blink the external LED. count is flashes then off (default 3, 0 to keep blinking). "
            "interval_ms is the duration of each on or off phase (500 for once per second).",
            PropertyList({Property("count", kPropertyTypeInteger, 3, 0, 100),
                          Property("interval_ms", kPropertyTypeInteger, 500, 200, 5000)}),
            [this](const PropertyList& properties) -> ToolResult {
                // Start with a dark gap if already lit so every requested flash is visible.
                SetSteady(!power_);
                const int count = properties["count"].value<int>();
                flashes_left_ = count == 0 ? -1 : count;
                interval_ms_ = properties["interval_ms"].value<int>();
                if (!ArmTimer()) {
                    return std::unexpected("Could not start LED blinking");
                }
                return true;
            });
    }
};
#endif  // __LAMP_CONTROLLER_H__
