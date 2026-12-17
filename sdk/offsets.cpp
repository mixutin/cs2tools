#include "offsets.hpp"
#include "schema.hpp"
#include "core/log.hpp"

namespace cs2tools::sdk {

namespace {
Offsets g_offs{};

int32_t nv(const char* klass, const char* field) {
    return Schema::get().netvar("client.dll", klass, field);
}
}

Offsets& offs() { return g_offs; }

bool resolve_offsets() {
    g_offs.ent.game_scene_node   = nv("C_BaseEntity",          "m_pGameSceneNode");
    g_offs.ent.health            = nv("C_BaseEntity",          "m_iHealth");
    g_offs.ent.life_state        = nv("C_BaseEntity",          "m_lifeState");
    g_offs.ent.team_num          = nv("C_BaseEntity",          "m_iTeamNum");
    g_offs.ent.owner_entity      = nv("C_BaseEntity",          "m_hOwnerEntity");
    g_offs.ent.owner_handle      = nv("C_BaseEntity",          "m_CBodyComponent");

    g_offs.scene.origin             = nv("CGameSceneNode",     "m_vecOrigin");
    g_offs.scene.abs_origin         = nv("CGameSceneNode",     "m_vecAbsOrigin");
    g_offs.scene.dormant            = nv("CGameSceneNode",     "m_bDormant");
    g_offs.scene.model_state        = nv("CSkeletonInstance",  "m_modelState");
    g_offs.scene.bone_matrix        = g_offs.scene.model_state >= 0 ? g_offs.scene.model_state + 0x80 : -1;
    g_offs.scene.skeleton_instance  = nv("CGameSceneNode",     "m_hModel");

    g_offs.pawn.view_angles      = nv("C_CSPlayerPawnBase",    "m_angEyeAngles");
    g_offs.pawn.view_offset      = nv("C_BaseModelEntity",     "m_vecViewOffset");
    g_offs.pawn.velocity         = nv("C_BaseEntity",          "m_vecBaseVelocity");
    g_offs.pawn.aim_punch        = nv("C_CSPlayerPawnBase",    "m_aimPunchAngle");
    g_offs.pawn.spotted_state    = nv("C_CSPlayerPawnBase",    "m_entitySpottedState");
    g_offs.pawn.flags            = nv("C_BaseEntity",          "m_fFlags");
    g_offs.pawn.active_weapon    = nv("C_BaseCombatCharacter", "m_pWeaponServices");
    g_offs.pawn.glow_property    = nv("C_BaseModelEntity",     "m_Glow");
    g_offs.pawn.shots_fired      = nv("C_CSPlayerPawnBase",    "m_iShotsFired");
    g_offs.pawn.weapon_services  = nv("C_CSPlayerPawnBase",    "m_pWeaponServices");
    g_offs.pawn.item_services    = nv("C_CSPlayerPawnBase",    "m_pItemServices");

    g_offs.ctrl.pawn_handle      = nv("CCSPlayerController",   "m_hPlayerPawn");
    g_offs.ctrl.sanitized_name   = nv("CBasePlayerController", "m_iszPlayerName");
    g_offs.ctrl.is_local_player  = nv("CCSPlayerController",   "m_bIsLocalPlayerController");
    g_offs.ctrl.ping             = nv("CCSPlayerController",   "m_iPing");

    g_offs.weap.clip1                   = nv("C_BasePlayerWeapon", "m_iClip1");
    g_offs.weap.reserve_ammo            = nv("C_BasePlayerWeapon", "m_pReserveAmmo");
    g_offs.weap.next_primary_attack_tick = nv("C_BasePlayerWeapon", "m_nNextPrimaryAttackTick");
    g_offs.weap.item_def_index          = nv("C_EconEntity",       "m_AttributeManager");

    const auto& o = g_offs;
    char line[160];
    std::snprintf(line, sizeof(line),
        "offs health=0x%X node=0x%X abs=0x%X angles=0x%X flags=0x%X pawn=0x%X",
        o.ent.health, o.ent.game_scene_node, o.scene.abs_origin,
        o.pawn.view_angles, o.pawn.flags, o.ctrl.pawn_handle);
    core::log::ring().push(line);

    return o.ent.health > 0 && o.scene.abs_origin > 0 && o.ctrl.pawn_handle > 0;
}

}
