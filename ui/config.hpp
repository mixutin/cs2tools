#pragma once
#include <atomic>

namespace cs2tools::ui {

struct Config {
    struct {
        bool  enable       = false;
        bool  visible_only = true;
        bool  draw_fov     = false;
        int   key_bind     = 0x06;
        float fov          = 5.0f;
        float smooth       = 3.0f;
        int   bone         = 0;
    } aim;

    struct {
        bool enable   = true;
        bool box      = true;
        bool name     = true;
        bool hp       = true;
        bool weapon   = false;
        bool skeleton = false;
        bool team     = false;
        bool snaplines = false;
        float max_distance = 0.0f;
    } esp;

    struct {
        bool trigger        = false;
        int  trigger_key    = 0x01;
        int  trigger_delay_ms = 50;
    } trigger;

    struct {
        bool chams = false;
        bool glow  = false;
    } visuals;

    struct {
        bool bhop         = false;
        bool autostrafe   = false;
        bool autoaccept   = true;
        bool rcs          = false;
        float rcs_scale_x = 2.0f;
        float rcs_scale_y = 2.0f;
    } misc;

    std::atomic<bool> menu_open{false};
};

Config& cfg();

}
