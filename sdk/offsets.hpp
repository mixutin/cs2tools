#pragma once
#include <cstdint>

namespace cs2tools::sdk {

struct Offsets {
    struct {
        int32_t game_scene_node;
        int32_t health;
        int32_t life_state;
        int32_t team_num;
        int32_t owner_entity;
        int32_t owner_handle;
    } ent;

    struct {
        int32_t origin;
        int32_t abs_origin;
        int32_t bone_matrix;
        int32_t dormant;
        int32_t model_state;
        int32_t skeleton_instance;
    } scene;

    struct {
        int32_t view_angles;
        int32_t view_offset;
        int32_t velocity;
        int32_t aim_punch;
        int32_t spotted_state;
        int32_t flags;
        int32_t active_weapon;
        int32_t glow_property;
        int32_t shots_fired;
        int32_t weapon_services;
        int32_t item_services;
    } pawn;

    struct {
        int32_t pawn_handle;
        int32_t sanitized_name;
        int32_t is_local_player;
        int32_t ping;
    } ctrl;

    struct {
        int32_t clip1;
        int32_t reserve_ammo;
        int32_t next_primary_attack_tick;
        int32_t item_def_index;
    } weap;
};

Offsets& offs();
bool resolve_offsets();

}
