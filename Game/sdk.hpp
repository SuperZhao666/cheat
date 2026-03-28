#pragma once
#include <Windows.h>
#include <map>
#include <d3d9types.h>
#include <vector>
#include "../Driver/driver.hpp"
#include <ctype.h>
#include <iostream>
#define M_PI 3.14159265358979323846264338327950288419716939937510
#define RadianToURotation 180 / M_PI

namespace UE4Structs
{
	// UE4 动态数组模板类
	template<class T>
	class TArray
	{
	public:

		int Num() const
		{
			return ArrayNum;
		};

		uint32_t Max() const
		{
			return ArrayMax;
		};

		T& operator[](uint32_t i) const
		{
			return AllocatorInstance[i];
		};

		T& operator[](uint32_t i)
		{
			return AllocatorInstance[i];
		};

		bool IsValidIndex(uint32_t i) const
		{
			return i < Num();
		}

		T* AllocatorInstance;
		uint32_t ArrayNum;
		uint32_t ArrayMax;
	};

	// 缓存队伍颜色枚举
	enum class ECachedTeamColor {
		CachedTeamColor_Invalid = 0,    // 无效
		CachedTeamColor_Friendly = 1,   // 友方
		CachedTeamColor_Enemy = 2,      // 敌方
		CachedTeamColor_Absolute = 3,   // 绝对
		CachedTeamColor_MAX = 4
	};

	// 瓦罗兰特生命值结构
	struct ValorantHp {
		float hp;          // 当前生命值
		float maxHp;       // 最大生命值
		float shield;      // 护盾值
		float maxShield;   // 最大护盾值
	};

	// UE4 文本结构
	struct FText
	{
		char _padding_[0x18];
		PWCHAR Name;       // 文本内容
		DWORD Length;      // 文本长度
	};

	// 装备状态枚举
	enum class EAresEquippableState
	{
		Unknown = 0,       // 未知
		Idle = 1,          // 空闲
		Equipping = 2,     // 装备中
		Inspecting = 3,    // 检视中
		Attacking = 4,     // 攻击中
		Firing = 5,        // 射击中
		Reloading = 6,     // 换弹中
		ADS_Idle = 7,      // 开镜空闲
		ADS_Firing = 8,    // 开镜射击
		Count = 9,
		EAresEquippableState_MAX = 10,
	};

	// 炸弹点位枚举
	enum class BombSiteEnum
	{
		NewEnumerator0 = 0,  // A点
		NewEnumerator1 = 1,  // B点
		NewEnumerator2 = 2,  // C点
		BombSiteEnum_MAX = 3,
	};

	// FName 条目句柄
	struct FNameEntryHandle {
		uint16_t bIsWide : 1;   // 是否宽字符
		uint16_t Len : 15;      // 长度
	};

	// FName 条目
	struct FNameEntry {

		int32_t ComparisonId;
		FNameEntryHandle Header;
		union
		{
			char    AnsiName[1024];     // ANSI 名称
			wchar_t    WideName[1024];  // 宽字符名称
		};


		wchar_t const* GetWideName() const { return WideName; }
		char const* GetAnsiName() const { return AnsiName; }
		bool IsWide() const { return Header.bIsWide; }
	};

	// 瓦罗兰特实体结构
	typedef struct _ValEntity {
		uintptr_t Actor;           // Actor 地址
		uintptr_t mesh;            // 网格地址
		uintptr_t bone_array;      // 骨骼数组
		uintptr_t root_component;  // 根组件
	}ValEntity;
	inline std::vector<ValEntity> ValList;

	// 瓦罗兰特实体结构2 (用于物品/炸弹)
	typedef struct _ValEntity2 {
		uint64_t Actor;            // Actor 地址
		bool aspike;               // 是否为爆能器
	}ValEntity2;
	inline std::vector<ValEntity2> ValList2;

	// 二维向量
	struct Vector2 {
		float x;
		float y;
	};

	// 三维向量类
	class Vector3 {
	public:
		Vector3() : x(0.f), y(0.f), z(0.f) {}
		Vector3(float _x, float _y, float _z) : x(_x), y(_y), z(_z) {}
		~Vector3() {}

		float x;
		float y;
		float z;

		// 点积
		inline float Dot(Vector3 v) {
			return x * v.x + y * v.y + z * v.z;
		}

		// 距离计算
		inline float Distance(Vector3 v) {
			return float(sqrtf(powf(v.x - x, 2.0) + powf(v.y - y, 2.0) + powf(v.z - z, 2.0)));
		}

		Vector3 operator+(Vector3 v) {
			return Vector3(x + v.x, y + v.y, z + v.z);
		}

		Vector3 operator*(float factor) {
			return Vector3(x * factor, y * factor, z * factor);
		}

		Vector3 operator-(Vector3 v) {
			return Vector3(x - v.x, y - v.y, z - v.z);
		}

		// 向量长度
		inline float Length() {
			return sqrtf((x * x) + (y * y) + (z * z));
		}

		// 二维长度
		inline float Length2D() {
			return sqrtf((x * x) + (y * y));
		}

		// 角度钳制
		Vector3 Clamp()
		{
			Vector3 clamped = { x, y, 0 };
			while (clamped.y < -180.0f)
				clamped.y += 360.0f;
			while (clamped.y > 180.0f)
				clamped.y -= 360.0f;
			while (clamped.x < -180.0f)
				clamped.x += 360.0f;
			while (clamped.x > 180.0f)
				clamped.x -= 360.0f;
			return clamped;
		}

		// 转换为旋转器
		Vector3 ToRotator()
		{
			Vector3 rotator;
			rotator.x = -(float)atan(z / Length2D()) * (float)(180.0f / 3.14159265358979323846);
			rotator.y = (float)atan(y / x) * (float)(180.0f / 3.14159265358979323846);
			rotator.z = (float)0.f;
			if (x >= 0.f)
				rotator.y += 180.0f;
			return rotator;
		}

		// 向量模长
		__forceinline float Magnitude() const {
			return sqrtf(x * x + y * y + z * z);
		}

		// 向量归一化
		__forceinline Vector3 Normalize() {
			Vector3 vector;
			float length = this->Magnitude();

			if (length != 0) {
				vector.x = x / length;
				vector.y = y / length;
				vector.z = z / length;
			}
			else {
				vector.x = vector.y = 0.0f;
				vector.z = 1.0f;
			}
			return vector;
		}
	};

	// UE4 三维向量
	class FVector {
	public:
		FVector() : x(0.f), y(0.f), z(0.f) {}
		FVector(float _x, float _y, float _z) : x(_x), y(_y), z(_z) {}
		~FVector() {}

		float x;
		float y;
		float z;

		// 点积
		inline float Dot(FVector v) {
			return x * v.x + y * v.y + z * v.z;
		}

		// 距离计算
		inline float Distance(FVector v) {
			return float(sqrtf(powf(v.x - x, 2.0) + powf(v.y - y, 2.0) + powf(v.z - z, 2.0)));
		}

		FVector operator+(FVector v) {
			return FVector(x + v.x, y + v.y, z + v.z);
		}

		FVector operator-(FVector v) {
			return FVector(x - v.x, y - v.y, z - v.z);
		}
		FVector operator/(float flDiv) {
			return FVector(x / flDiv, y / flDiv, z / flDiv);
		}

		FVector operator*(float Scale) {

			return FVector(x * Scale, y * Scale, z * Scale);
		}
		inline float Length() {
			return sqrtf((x * x) + (y * y) + (z * z));
		}
		FVector operator-=(FVector v) {

			x -= v.x;
			y -= v.y;
			z -= v.z;
			return *this;
		}
	};

	// UE4 旋转器
	class FRotator {
	public:
		FRotator() : Pitch(0.f), Yaw(0.f), Roll(0.f) {}
		FRotator(float _x, float _y, float _z) : Pitch(_x), Yaw(_y), Roll(_z) {}
		~FRotator() {}
		float Pitch;  // 俯仰角
		float Yaw;    // 偏航角
		float Roll;   // 翻滚角

		// 转换为向量
		inline FVector ToVector()
		{
			float angle, sr, sp, sy, cr, cp, cy;

			angle = this->Yaw * (M_PI * 2 / 360);
			sy = sin(angle);
			cy = cos(angle);

			angle = this->Pitch * (M_PI * 2 / 360);
			sp = sin(angle);
			cp = cos(angle);

			angle = this->Roll * (M_PI * 2 / 360);
			sr = sin(angle);
			cr = cos(angle);

			return FVector(cp * cy, cp * sy, -sp);
		}

	};

	// 二维向量
	struct FVector2D {
	public:
		float x;
		float y;

		inline FVector2D() : x(0), y(0) {}
		inline FVector2D(float x, float y) : x(x), y(y) {}

		inline float Distance(FVector2D v) {
			return sqrtf(((v.x - x) * (v.x - x) + (v.y - y) * (v.y - y)));
		}

		inline FVector2D operator+(const FVector2D& v) const {
			return FVector2D(x + v.x, y + v.y);
		}

		inline FVector2D operator-(const FVector2D& v) const {
			return FVector2D(x - v.x, y - v.y);
		}
	};

	// 目标结构
	struct Target
	{
		uintptr_t entity;     // 实体地址
		FVector headPos;      // 头部位置
		float fovDist;        // 视野距离

		Target(uintptr_t e, FVector hp, float fd) : entity(e), headPos(hp), fovDist(fd) {}
	};

	// 生成旋转矩阵
	D3DXMATRIX Matrix(FVector rot)
	{
		float radPitch = (rot.x * float(M_PI) / 180.f);
		float radYaw = (rot.y * float(M_PI) / 180.f);
		float radRoll = (rot.z * float(M_PI) / 180.f);

		float SP = sinf(radPitch);
		float CP = cosf(radPitch);
		float SY = sinf(radYaw);
		float CY = cosf(radYaw);
		float SR = sinf(radRoll);
		float CR = cosf(radRoll);

		D3DMATRIX matrix;
		matrix.m[0][0] = CP * CY;
		matrix.m[0][1] = CP * SY;
		matrix.m[0][2] = SP;
		matrix.m[0][3] = 0.f;

		matrix.m[1][0] = SR * SP * CY - CR * SY;
		matrix.m[1][1] = SR * SP * SY + CR * CY;
		matrix.m[1][2] = -SR * CP;
		matrix.m[1][3] = 0.f;

		matrix.m[2][0] = -(CR * SP * CY + SR * SY);
		matrix.m[2][1] = CY * SR - CR * SP * SY;
		matrix.m[2][2] = CR * CP;
		matrix.m[2][3] = 0.f;

		matrix.m[3][0] = 0;
		matrix.m[3][1] = 0;
		matrix.m[3][2] = 0;
		matrix.m[3][3] = 1.f;

		return matrix;
	}

	// 四元数
	struct FQuat
	{
		float x;
		float y;
		float z;
		float w;
	};

	// 变换结构
	struct FTransform
	{
		FQuat rot;              // 旋转
		FVector translation;    // 平移
		char pad[4];
		FVector scale;          // 缩放
		char pad1[4];

		// 转换为带缩放的矩阵
		D3DMATRIX ToMatrixWithScale()
		{
			D3DMATRIX m;
			m._41 = translation.x;
			m._42 = translation.y;
			m._43 = translation.z;

			float x2 = rot.x + rot.x;
			float y2 = rot.y + rot.y;
			float z2 = rot.z + rot.z;

			float xx2 = rot.x * x2;
			float yy2 = rot.y * y2;
			float zz2 = rot.z * z2;
			m._11 = (1.0f - (yy2 + zz2)) * scale.x;
			m._22 = (1.0f - (xx2 + zz2)) * scale.y;
			m._33 = (1.0f - (xx2 + yy2)) * scale.z;

			float yz2 = rot.y * z2;
			float wx2 = rot.w * x2;
			m._32 = (yz2 - wx2) * scale.z;
			m._23 = (yz2 + wx2) * scale.y;

			float xy2 = rot.x * y2;
			float wz2 = rot.w * z2;
			m._21 = (xy2 - wz2) * scale.y;
			m._12 = (xy2 + wz2) * scale.x;

			float xz2 = rot.x * z2;
			float wy2 = rot.w * y2;
			m._31 = (xz2 + wy2) * scale.z;
			m._13 = (xz2 - wy2) * scale.x;

			m._14 = 0.0f;
			m._24 = 0.0f;
			m._34 = 0.0f;
			m._44 = 1.0f;

			return m;
		}
	};

	// 矩阵乘法
	D3DMATRIX MatrixMultiplication(D3DMATRIX pM1, D3DMATRIX pM2)
	{
		D3DMATRIX pOut;
		pOut._11 = pM1._11 * pM2._11 + pM1._12 * pM2._21 + pM1._13 * pM2._31 + pM1._14 * pM2._41;
		pOut._12 = pM1._11 * pM2._12 + pM1._12 * pM2._22 + pM1._13 * pM2._32 + pM1._14 * pM2._42;
		pOut._13 = pM1._11 * pM2._13 + pM1._12 * pM2._23 + pM1._13 * pM2._33 + pM1._14 * pM2._43;
		pOut._14 = pM1._11 * pM2._14 + pM1._12 * pM2._24 + pM1._13 * pM2._34 + pM1._14 * pM2._44;
		pOut._21 = pM1._21 * pM2._11 + pM1._22 * pM2._21 + pM1._23 * pM2._31 + pM1._24 * pM2._41;
		pOut._22 = pM1._21 * pM2._12 + pM1._22 * pM2._22 + pM1._23 * pM2._32 + pM1._24 * pM2._42;
		pOut._23 = pM1._21 * pM2._13 + pM1._22 * pM2._23 + pM1._23 * pM2._33 + pM1._24 * pM2._43;
		pOut._24 = pM1._21 * pM2._14 + pM1._22 * pM2._24 + pM1._23 * pM2._34 + pM1._24 * pM2._44;
		pOut._31 = pM1._31 * pM2._11 + pM1._32 * pM2._21 + pM1._33 * pM2._31 + pM1._34 * pM2._41;
		pOut._32 = pM1._31 * pM2._12 + pM1._32 * pM2._22 + pM1._33 * pM2._32 + pM1._34 * pM2._42;
		pOut._33 = pM1._31 * pM2._13 + pM1._32 * pM2._23 + pM1._33 * pM2._33 + pM1._34 * pM2._43;
		pOut._34 = pM1._31 * pM2._14 + pM1._32 * pM2._24 + pM1._33 * pM2._34 + pM1._34 * pM2._44;
		pOut._41 = pM1._41 * pM2._11 + pM1._42 * pM2._21 + pM1._43 * pM2._31 + pM1._44 * pM2._41;
		pOut._42 = pM1._41 * pM2._12 + pM1._42 * pM2._22 + pM1._43 * pM2._32 + pM1._44 * pM2._42;
		pOut._43 = pM1._41 * pM2._13 + pM1._42 * pM2._23 + pM1._43 * pM2._33 + pM1._44 * pM2._43;
		pOut._44 = pM1._41 * pM2._14 + pM1._42 * pM2._24 + pM1._43 * pM2._34 + pM1._44 * pM2._44;

		return pOut;
	}

	// 最小视图信息 (相机视角)
	struct FMinimalViewInfo {
		FVector Location;  // 相机位置
		FVector Rotation;  // 相机旋转
		float FOV;         // 视野角度
	};

	// 相机缓存条目
	struct FCameraCacheEntry {
		float Timestamp;               // 时间戳
		char pad_4[0xc];               // 填充
		struct FMinimalViewInfo POV;   // 视角信息
	};

	// 另一种动态数组模板
	template<class T>
	class TArrayDrink {

	public:
		TArrayDrink() {
			Data = NULL;
			Count = 0;
			Max = 0;
		};

		T operator[](uint64_t i) const {
			return read<uintptr_t>(((uintptr_t)Data) + i * sizeof(T));
		};

		T* Data;
		unsigned int Count;
		unsigned int Max;
	};
}

// 颜色结构
namespace ColorStructs
{

	typedef struct
	{
		DWORD R;  // 红
		DWORD G;  // 绿
		DWORD B;  // 蓝
		DWORD A;  // 透明度
	}RGBA;

	// 预定义颜色类
	class Color
	{
	public:
		RGBA red = { 255,0,0,255 };              // 红色
		RGBA Magenta = { 255,0,255,255 };        // 洋红
		RGBA yellow = { 255,255,0,255 };         // 黄色
		RGBA grayblue = { 128,128,255,255 };     // 灰蓝
		RGBA green = { 128,224,0,255 };          // 绿色
		RGBA darkgreen = { 0,224,128,255 };      // 深绿
		RGBA brown = { 192,96,0,255 };           // 棕色
		RGBA pink = { 255,168,255,255 };         // 粉色
		RGBA DarkYellow = { 216,216,0,255 };     // 深黄
		RGBA SilverWhite = { 236,236,236,255 };  // 银白
		RGBA purple = { 144,0,255,255 };         // 紫色
		RGBA Navy = { 88,48,224,255 };           // 海军蓝
		RGBA skyblue = { 0,136,255,255 };        // 天蓝
		RGBA graygreen = { 128,160,128,255 };    // 灰绿
		RGBA blue = { 0,96,192,255 };            // 蓝色
		RGBA orange = { 255,128,0,255 };         // 橙色
		RGBA peachred = { 255,80,128,255 };      // 桃红
		RGBA reds = { 255,128,192,255 };         // 浅红
		RGBA darkgray = { 96,96,96,255 };        // 深灰
		RGBA Navys = { 0,0,128,255 };            // 深海军蓝
		RGBA darkgreens = { 0,128,0,255 };       // 深绿
		RGBA darkblue = { 0,128,128,255 };       // 深蓝
		RGBA redbrown = { 128,0,0,255 };         // 红棕
		RGBA purplered = { 128,0,128,255 };      // 紫红
		RGBA greens = { 25,255,25,140 };         // 亮绿
		RGBA envy = { 0,255,255,255 };           // 青色
		RGBA black = { 0,0,0,255 };              // 黑色
		RGBA neger = { 215, 240, 180, 255 };
		RGBA negernot = { 222, 180, 200, 255 };
		RGBA gray = { 128,128,128,255 };         // 灰色
		RGBA white = { 255,255,255,255 };        // 白色
		RGBA blues = { 30,144,255,255 };         // 道奇蓝
		RGBA lightblue = { 135,206,250,255 };    // 浅蓝
		RGBA Scarlet = { 220, 20, 60, 160 };     // 猩红
		RGBA white_ = { 255,255,255,200 };
		RGBA gray_ = { 128,128,128,200 };
		RGBA black_ = { 0,0,0,200 };
		RGBA red_ = { 255,0,0,200 };
		RGBA Magenta_ = { 255,0,255,200 };
		RGBA yellow_ = { 255,255,0,200 };
		RGBA grayblue_ = { 128,128,255,200 };
		RGBA green_ = { 128,224,0,200 };
		RGBA darkgreen_ = { 0,224,128,200 };
		RGBA brown_ = { 192,96,0,200 };
		RGBA pink_ = { 255,168,255,200 };
		RGBA darkyellow_ = { 216,216,0,200 };
		RGBA silverwhite_ = { 236,236,236,200 };
		RGBA purple_ = { 144,0,255,200 };
		RGBA Blue_ = { 88,48,224,200 };
		RGBA skyblue_ = { 0,136,255,200 };
		RGBA graygreen_ = { 128,160,128,200 };
		RGBA blue_ = { 0,96,192,200 };
		RGBA orange_ = { 255,128,0,200 };
		RGBA pinks_ = { 255,80,128,200 };
		RGBA Fuhong_ = { 255,128,192,200 };
		RGBA darkgray_ = { 96,96,96,200 };
		RGBA Navy_ = { 0,0,128,200 };
		RGBA darkgreens_ = { 0,128,0,200 };
		RGBA darkblue_ = { 0,128,128,200 };
		RGBA redbrown_ = { 128,0,0,200 };
		RGBA purplered_ = { 128,0,128,200 };
		RGBA greens_ = { 0,255,0,200 };
		RGBA envy_ = { 0,255,255,200 };

		RGBA glassblack = { 0, 0, 0, 160 };      // 玻璃黑
		RGBA GlassBlue = { 65,105,225,80 };      // 玻璃蓝
		RGBA glassyellow = { 255,255,0,160 };    // 玻璃黄
		RGBA glass = { 200,200,200,60 };         // 玻璃效果

		RGBA filled = { 0, 0, 0, 150 };          // 填充色

		RGBA Plum = { 221,160,221,160 };         // 梅红

	};
	inline Color Col;
}

namespace Camera
{
	inline FVector CameraLocation(0, 0, 0);
	inline FVector CameraRotation(0, 0, 0);
	inline float FOV;
}

namespace Globals
{
	inline uintptr_t PlayerController;
	inline uintptr_t PlayerCameraManager;
	inline uintptr_t LocalPlayer;
	inline int MyTeamID;
	inline uintptr_t MyUniqueID;
	inline FVector MyRelativeLocation;
}

inline GWorld* UWorld;
inline GGameInstance* UGameInstance;
inline GLocalPlayer* ULocalPlayer;
inline GPlayerController* APlayerController;
inline GPawn* APawn;
inline GPrivatePawn* APrivatePawn;
inline GULevel* ULevel;
inline GUSkeletalMeshComponent* USkeletalMeshComponent;
