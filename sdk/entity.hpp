#pragma once
#include "offsets.hpp"
#include <cstdint>
#include <cstring>

namespace cs2tools::sdk {

struct Vec3 { float x, y, z; };
struct QAngle { float pitch, yaw, roll; };

template<typename T>
T& at(void* base, int32_t offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(base) + offset);
}

template<typename T>
const T& at(const void* base, int32_t offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const uint8_t*>(base) + offset);
}

class CHandle {
public:
    uint32_t raw = 0xFFFFFFFF;
    uint16_t index() const { return raw & 0x7FFF; }
    bool valid() const { return raw != 0xFFFFFFFF; }
};
static_assert(sizeof(CHandle) == 4);

class CGameSceneNode {
public:
    const Vec3& abs_origin() const { return at<Vec3>(this, offs().scene.abs_origin); }
    bool dormant() const { return at<bool>(this, offs().scene.dormant); }
    void* bone_array() const {
        const int32_t mat = offs().scene.bone_matrix;
        if (mat < 0) return nullptr;
        return *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(this) + mat);
    }
};

class CBaseEntity {
public:
    CGameSceneNode* scene_node() const {
        return at<CGameSceneNode*>(this, offs().ent.game_scene_node);
    }
    int32_t health() const { return at<int32_t>(this, offs().ent.health); }
    uint8_t team()   const { return at<uint8_t>(this, offs().ent.team_num); }
    uint8_t life()   const { return at<uint8_t>(this, offs().ent.life_state); }
    bool alive()     const { return life() == 0 && health() > 0; }
};

class CCSPlayerPawn : public CBaseEntity {
public:
    const QAngle& view_angles() const { return at<QAngle>(this, offs().pawn.view_angles); }
    const Vec3&   view_offset() const { return at<Vec3>(this,   offs().pawn.view_offset); }
    const QAngle& aim_punch()   const { return at<QAngle>(this, offs().pawn.aim_punch); }
    uint32_t      flags()       const { return at<uint32_t>(this, offs().pawn.flags); }
    bool          on_ground()   const { return flags() & 1u; }

    Vec3 eye_pos() const {
        const Vec3 o = scene_node()->abs_origin();
        const Vec3 off = view_offset();
        return { o.x + off.x, o.y + off.y, o.z + off.z };
    }
};

class CCSPlayerController {
public:
    CHandle pawn_handle() const { return at<CHandle>(this, offs().ctrl.pawn_handle); }
    bool is_local()       const { return at<bool>(this, offs().ctrl.is_local_player); }
    const char* name()    const {
        return reinterpret_cast<const char*>(
            reinterpret_cast<const uint8_t*>(this) + offs().ctrl.sanitized_name);
    }
};

}
