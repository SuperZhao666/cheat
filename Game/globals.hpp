#pragma once
#include <Windows.h>
#include <cstddef>
#include <string>

// FIX: 【模块接口契约-命名空间冲突】统一命名空间命名规范，避免大小写混淆
namespace Globals
{
    inline HWND Entryhwnd = NULL;
    inline int processid = 0;
}

namespace offsets
{
    inline std::ptrdiff_t uworld_state = 0xC0CC120;
    inline std::ptrdiff_t uworld_alt = 0xC0CC120;
    inline std::ptrdiff_t fname_state = 0xC25FB80;
    inline std::ptrdiff_t fname_state_alt = 0xC25FB80;
    inline std::ptrdiff_t fname_key = 0xC25FBB8;
    inline std::ptrdiff_t fnamepool = 0xC25FB80;
    inline std::ptrdiff_t fnamepool_alt = 0xC25FB80;

    inline std::ptrdiff_t process_event = 0x1AF6470;
    inline std::ptrdiff_t static_find_object = 0x1B1F7C0;
    inline std::ptrdiff_t static_load_object = 0x1B232F0;
    inline std::ptrdiff_t bone_matrix = 0x4071D70;
    inline std::ptrdiff_t set_outline_mode = 0x40064F0;
    inline std::ptrdiff_t set_outline_mode_alt = 0x40064F0;

    inline std::ptrdiff_t persistent_level = 0x0038;
    inline std::ptrdiff_t game_instance = 0x01D8;
    inline std::ptrdiff_t game_state = 0x0178;
    inline std::ptrdiff_t localplayer = 0x0040;
    inline std::ptrdiff_t player_controller = 0x0038;
    inline std::ptrdiff_t acknowledged_pawn = 0x0510;
    inline std::ptrdiff_t player_state = 0x0480;
    inline std::ptrdiff_t player_array = 0x0478;
    inline std::ptrdiff_t spawned_character = 0x0B48;
    inline std::ptrdiff_t pawn_private = 0x04E0;
    inline std::ptrdiff_t my_hud = 0x0518;
    inline std::ptrdiff_t unique_id = 0x0038;
    inline std::ptrdiff_t actor_id = 0x0018;
    inline std::ptrdiff_t actor_array = 0x00A0;

    inline std::ptrdiff_t root_component = 0x0288;
    inline std::ptrdiff_t relative_location = 0x0170;
    inline std::ptrdiff_t relative_rotation = 0x0188;
    inline std::ptrdiff_t component_to_world = 0x02D0;
    inline std::ptrdiff_t mesh_component = 0x04E8;
    inline std::ptrdiff_t mesh_1p = 0x0E10;
    inline std::ptrdiff_t mesh_cosmetic_3p = 0x0F40;
    inline std::ptrdiff_t bone_array = 0x0738;
    inline std::ptrdiff_t bone_array_cache = 0x0748;
    inline std::ptrdiff_t bone_count = 0x0740;
    inline std::ptrdiff_t bounds_scale = 0x0474;
    inline std::ptrdiff_t last_submit_time = 0x0478;
    inline std::ptrdiff_t last_render_time = 0x047C;

    inline std::ptrdiff_t damage_handler = 0x0C68;
    inline std::ptrdiff_t damage_sections = 0x01E8;
    inline std::ptrdiff_t health = 0x0200;
    inline std::ptrdiff_t is_dormant = 0x021D;
    inline std::ptrdiff_t error_retries = 0x0470;
    inline std::ptrdiff_t shieldlife = 0x0208;
    inline std::ptrdiff_t shieldmaxlife = 0x020C;

    inline std::ptrdiff_t team_component = 0x0690;
    inline std::ptrdiff_t team_component_alt = 0x06A8;
    inline std::ptrdiff_t team_id = 0x00F8;
    inline std::ptrdiff_t was_ally = 0x0F58;
    inline std::ptrdiff_t was_ally_alt = 0x0F59;
    inline std::ptrdiff_t ping = 0x03D4;
    inline std::ptrdiff_t player_name_private = 0x04B8;
    inline std::ptrdiff_t platform_player = 0x06A0;
    inline std::ptrdiff_t competitive_tier = 0x068C;
    inline std::ptrdiff_t account_level = 0x075C;

    inline std::ptrdiff_t camera_manager = 0x0540;
    inline std::ptrdiff_t control_rotation = 0x04E0;
    inline std::ptrdiff_t camera_private = 0x17B0;
    inline std::ptrdiff_t camera_pov_location = 900;
    inline std::ptrdiff_t camera_pov_rotation = 918;
    inline std::ptrdiff_t camera_pov_fov = 930;

    inline std::ptrdiff_t inventory = 0x09A8;
    inline std::ptrdiff_t current_equippable = 0x0248;
    inline std::ptrdiff_t weapon_state = 0x0CF8;

    inline std::ptrdiff_t spike_timer = 0x05A8;
    inline std::ptrdiff_t spike_site = 0x05B8;
    inline std::ptrdiff_t spike_defuse_progress = 0x05D0;

    inline std::ptrdiff_t apawn = acknowledged_pawn;
    inline std::ptrdiff_t mesh = mesh_component;
    inline std::ptrdiff_t root_position = relative_location;
    inline std::ptrdiff_t root_location = relative_rotation;
    inline std::ptrdiff_t dormant = is_dormant;
    inline std::ptrdiff_t hud = my_hud;
}

namespace Settings
{
    inline bool bMenu = true;

    namespace Visuals
    {
        inline bool bRadar = false;
        inline bool bTrigger = false;
        inline bool bName = false;
        inline bool bWepName = false;
        inline bool bAutoAim = false;
        inline bool bDirectline = false;
        inline bool bDeathmatch = false;
        inline bool bSnaplines = false;
        inline bool bDistance = false;
        inline bool bTimer = false;
        inline bool bAbilites = false;
        inline bool bItem = false;
        inline bool bHeadBox = false;
        inline bool bBox = false;
        inline bool bFilled = false;
        inline bool bHealth = false;
        inline bool bSkeleton = false;
        inline bool bCross = false;
        inline bool bWatermark = false;
        inline bool bFovChanger = false;
        inline bool bAimbot = false;
        inline bool bSilent = false;
        inline bool bFov = false;
        inline bool Aimbott = false;
        inline bool RCSOpen = false;
        inline int keyselect = 0;
        inline int boneselect = 0;
        inline float FovValue = 100.0f;
        inline float SmoothValue = 1.0f;
        inline int BodyVal = 1;
        inline float BoxWidth = 1.0f;
    }
}
