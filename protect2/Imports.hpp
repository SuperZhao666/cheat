#pragma once

#include <Windows.h>
#include <TlHelp32.h>
#include <d3d9.h>
#include <dwmapi.h>
#include <cstdint>
#include <vector>
#include <string>
#include <string_view>
#include <thread>
#include <chrono>
#include <iostream>
#include <atomic>
#include <mutex>
#include <random>
#include <xmmintrin.h>
#include <emmintrin.h>

#pragma comment(lib, "d3d9.lib")
#pragma comment(lib, "dwmapi.lib")
