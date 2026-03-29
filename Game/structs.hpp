#pragma once
#define _USE_MATH_DEFINES
#include <cmath>
#include "sdk.hpp"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace UE4
{
	class SDK
	{
	public:
		static UE4Structs::FVector ProjectWorldToScreen(UE4Structs::FVector WorldLocation)
		{
			auto ViewInfo = readv<UE4Structs::FMinimalViewInfo>(GameGlobals::PlayerCameraManager + offsets::camera_private);
			Camera::CameraLocation = ViewInfo.Location;
			Camera::CameraRotation = ViewInfo.Rotation;
			Camera::FOV = ViewInfo.FOV;

			Camera::CameraRotation.x = (Camera::CameraRotation.x) * M_PI / 180.f;
			Camera::CameraRotation.y = (Camera::CameraRotation.y) * M_PI / 180.f;

			float FOVAngle = Camera::FOV;

			float width = GetSystemMetrics(SM_CXSCREEN);
			float height = GetSystemMetrics(SM_CYSCREEN);

			UE4Structs::FVector ScreenLocation = UE4Structs::FVector(0, 0, 0);

			UE4Structs::FVector AxisY = UE4Structs::FVector(sin(Camera::CameraRotation.y), cos(Camera::CameraRotation.y), 0);
			UE4Structs::FVector AxisX = UE4Structs::FVector(cos(Camera::CameraRotation.y), -sin(Camera::CameraRotation.y), 0);
			UE4Structs::FVector AxisZ = UE4Structs::FVector(0, 0, 1);

			UE4Structs::FVector vDelta = WorldLocation - Camera::CameraLocation;
			UE4Structs::FVector vTransformed = UE4Structs::FVector(vDelta.Dot(AxisY), vDelta.Dot(AxisX), vDelta.Dot(AxisZ));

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

		static UE4Structs::FVector GetEntityBone(uintptr_t mesh, int bone_id)
		{
			uintptr_t bone_array = readv<uintptr_t>(mesh + offsets::bone_array);
			UE4Structs::FTransform bone = readv<UE4Structs::FTransform>(bone_array + (bone_id * 0x30));
			UE4Structs::FTransform component_to_world = readv<UE4Structs::FTransform>(mesh + offsets::component_to_world);
			D3DMATRIX matrix = UE4Structs::MatrixMultiplication(bone.ToMatrixWithScale(), component_to_world.ToMatrixWithScale());
			return UE4Structs::FVector(matrix._41, matrix._42, matrix._43);
		}
	};
}

class GWorld
{
public:
	uintptr_t ULevel(uintptr_t World)
	{
		return readv<uintptr_t>(World + offsets::persistent_level);
	}
	uintptr_t GameInstance(uintptr_t World)
	{
		return readv<uintptr_t>(World + offsets::game_instance);
	}
	uintptr_t GameState(uintptr_t World)
	{
		return readv<uintptr_t>(World + offsets::game_state);
	}
};

class GGameInstance
{
public:
	uintptr_t ULocalPlayer(uintptr_t GameInstance)
	{
		return readv<uintptr_t>(readv<uintptr_t>(GameInstance + offsets::localplayer) + 0x0);
	}
};

class GLocalPlayer
{
public:
	uintptr_t APlayerController(uintptr_t LocalPlayer)
	{
		return readv<uintptr_t>(LocalPlayer + offsets::player_controller);
	}
};

class GPlayerController
{
public:
	uintptr_t APawn(uintptr_t PlayerController)
	{
		return readv<uintptr_t>(PlayerController + offsets::acknowledged_pawn);
	}
	uintptr_t APlayerState(uintptr_t PlayerController)
	{
		return readv<uintptr_t>(PlayerController + offsets::player_state);
	}
	uintptr_t APlayerCameraManager(uintptr_t PlayerController)
	{
		return readv<uintptr_t>(PlayerController + offsets::camera_manager);
	}
	uintptr_t AHUD(uintptr_t PlayerController)
	{
		return readv<uintptr_t>(PlayerController + offsets::my_hud);
	}
};

class GPawn
{
public:
	int TeamID(uintptr_t Pawn)
	{
		uintptr_t PlayerState = readv<uintptr_t>(Pawn + offsets::player_state);
		uintptr_t TeamComponent = readv<uintptr_t>(PlayerState + offsets::team_component);
		return readv<int>(TeamComponent + offsets::team_id);
	}
	uintptr_t UniqueID(uintptr_t Pawn)
	{
		return readv<uintptr_t>(Pawn + offsets::unique_id);
	}
	UE4Structs::FVector RelativeLocation(uintptr_t Pawn)
	{
		uintptr_t RootComponent = readv<uintptr_t>(Pawn + offsets::root_component);
		return readv<UE4Structs::FVector>(RootComponent + offsets::relative_location);
	}
	UE4Structs::FRotator RelativeRotation(uintptr_t Pawn)
	{
		uintptr_t RootComponent = readv<uintptr_t>(Pawn + offsets::root_component);
		return readv<UE4Structs::FRotator>(RootComponent + offsets::relative_rotation);
	}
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

class GPrivatePawn
{
public:
	uintptr_t USkeletalMeshComponent(uintptr_t Pawn)
	{
		return readv<uintptr_t>(Pawn + offsets::mesh_component);
	}
};

class GULevel
{
public:
	UE4Structs::TArrayDrink<uintptr_t> AActorArray(uintptr_t Level)
	{
		return readv<UE4Structs::TArrayDrink<uintptr_t>>(Level + offsets::actor_array);
	}
};

class GUSkeletalMeshComponent
{
public:
	int BoneCount(uintptr_t SkeletalMesh)
	{
		return readv<int>(SkeletalMesh + offsets::bone_count);
	}
};
