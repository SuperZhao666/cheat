#pragma once
#include "sdk.hpp"

namespace UE4
{
	class SDK
	{
	public:
		// 世界坐标转屏幕坐标
		static FVector ProjectWorldToScreen(FVector WorldLocation)
		{
			auto ViewInfo = readv<FMinimalViewInfo>(Globals::PlayerCameraManager + offsets::camera_private);
			Camera::CameraLocation = ViewInfo.Location;
			Camera::CameraRotation = ViewInfo.Rotation;
			Camera::FOV = ViewInfo.FOV;

			Camera::CameraRotation.x = (Camera::CameraRotation.x) * M_PI / 180.f;
			Camera::CameraRotation.y = (Camera::CameraRotation.y) * M_PI / 180.f;

			float FOVAngle = Camera::FOV;

			float width = GetSystemMetrics(SM_CXSCREEN);
			float height = GetSystemMetrics(SM_CYSCREEN);

			FVector ScreenLocation = FVector(0, 0, 0);

			FVector AxisY = FVector(sin(Camera::CameraRotation.y), cos(Camera::CameraRotation.y), 0);
			FVector AxisX = FVector(cos(Camera::CameraRotation.y), -sin(Camera::CameraRotation.y), 0);
			FVector AxisZ = FVector(0, 0, 1);

			FVector vDelta = WorldLocation - Camera::CameraLocation;
			FVector vTransformed = FVector(vDelta.Dot(AxisY), vDelta.Dot(AxisX), vDelta.Dot(AxisZ));

			if (vTransformed.x < 1.f)
				vTransformed.x = 1.f;

			float FovRatio = FOVAngle / 90.f;

			float ScreenCenterX = width / 2;
			float ScreenCenterY = height / 2;

			ScreenLocation.x = ScreenCenterX + vTransformed.y * (ScreenCenterX / tanf(FOVAngle * M_PI / 360.f)) / vTransformed.x;
			ScreenLocation.y = ScreenCenterY - vTransformed.z * (ScreenCenterX / tanf(FOVAngle * M_PI / 360.f)) / vTransformed.x;
			ScreenLocation.z = vTransformed.x;

			return ScreenLocation;
		}

		// 获取实体骨骼位置
		static FVector GetEntityBone(uintptr_t mesh, int bone_id)
		{
			uintptr_t bone_array = readv<uintptr_t>(mesh + offsets::bone_array);
			FTransform bone = readv<FTransform>(bone_array + (bone_id * 0x30));
			FTransform component_to_world = readv<FTransform>(mesh + offsets::component_to_world);
			D3DMATRIX matrix = UE4Structs::MatrixMultiplication(bone.ToMatrixWithScale(), component_to_world.ToMatrixWithScale());
			return FVector(matrix._41, matrix._42, matrix._43);
		}
	};
}

// 世界类
class GWorld
{
public:
	// 获取关卡
	uintptr_t ULevel(uintptr_t World)
	{
		return readv<uintptr_t>(World + offsets::persistent_level);
	}
	// 获取游戏实例
	uintptr_t GameInstance(uintptr_t World)
	{
		return readv<uintptr_t>(World + offsets::game_instance);
	}
	// 获取游戏状态
	uintptr_t GameState(uintptr_t World)
	{
		return readv<uintptr_t>(World + offsets::game_state);
	}
};

// 游戏实例类
class GGameInstance
{
public:
	// 获取本地玩家
	uintptr_t ULocalPlayer(uintptr_t GameInstance)
	{
		return readv<uintptr_t>(readv<uintptr_t>(GameInstance + offsets::localplayer) + 0x0);
	}
};

// 本地玩家类
class GLocalPlayer
{
public:
	// 获取玩家控制器
	uintptr_t APlayerController(uintptr_t LocalPlayer)
	{
		return readv<uintptr_t>(LocalPlayer + offsets::player_controller);
	}
};

// 玩家控制器类
class GPlayerController
{
public:
	// 获取Pawn
	uintptr_t APawn(uintptr_t PlayerController)
	{
		return readv<uintptr_t>(PlayerController + offsets::acknowledged_pawn);
	}
	// 获取玩家状态
	uintptr_t APlayerState(uintptr_t PlayerController)
	{
		return readv<uintptr_t>(PlayerController + offsets::player_state);
	}
	// 获取相机管理器
	uintptr_t APlayerCameraManager(uintptr_t PlayerController)
	{
		return readv<uintptr_t>(PlayerController + offsets::camera_manager);
	}
	// 获取HUD
	uintptr_t AHUD(uintptr_t PlayerController)
	{
		return readv<uintptr_t>(PlayerController + offsets::my_hud);
	}
};

// Pawn类
class GPawn
{
public:
	// 获取队伍ID
	int TeamID(uintptr_t Pawn)
	{
		uintptr_t PlayerState = readv<uintptr_t>(Pawn + offsets::player_state);
		uintptr_t TeamComponent = readv<uintptr_t>(PlayerState + offsets::team_component);
		return readv<int>(TeamComponent + offsets::team_id);
	}
	// 获取唯一ID
	uintptr_t UniqueID(uintptr_t Pawn)
	{
		return readv<uintptr_t>(Pawn + offsets::unique_id);
	}
	// 获取相对位置
	FVector RelativeLocation(uintptr_t Pawn)
	{
		uintptr_t RootComponent = readv<uintptr_t>(Pawn + offsets::root_component);
		return readv<FVector>(RootComponent + offsets::relative_location);
	}
	// 获取相对旋转
	FRotator RelativeRotation(uintptr_t Pawn)
	{
		uintptr_t RootComponent = readv<uintptr_t>(Pawn + offsets::root_component);
		return readv<FRotator>(RootComponent + offsets::relative_rotation);
	}
	// 获取生命值
	UE4Structs::ValorantHp Health(uintptr_t Pawn)
	{
		uintptr_t DamageHandler = readv<uintptr_t>(Pawn + offsets::damage_handler);
		UE4Structs::ValorantHp hp;
		hp.hp = readv<float>(DamageHandler + offsets::health);
		hp.maxHp = 100.f;
		hp.shield = readv<float>(DamageHandler + offsets::shieldlife);
		hp.maxShield = readv<float>(DamageHandler + offsets::shieldmaxlife);
		return hp;
	}
};

// 私有Pawn类
class GPrivatePawn
{
public:
	// 获取骨骼网格组件
	uintptr_t USkeletalMeshComponent(uintptr_t Pawn)
	{
		return readv<uintptr_t>(Pawn + offsets::mesh_component);
	}
};

// 关卡类
class GULevel
{
public:
	// 获取Actor数组
	UE4Structs::TArrayDrink<uintptr_t> AActorArray(uintptr_t Level)
	{
		return readv<UE4Structs::TArrayDrink<uintptr_t>>(Level + offsets::actor_array);
	}
};

// 骨骼网格组件类
class GUSkeletalMeshComponent
{
public:
	// 获取骨骼数量
	int BoneCount(uintptr_t SkeletalMesh)
	{
		return readv<int>(SkeletalMesh + offsets::bone_count);
	}
};
