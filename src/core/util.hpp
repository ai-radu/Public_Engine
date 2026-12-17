#pragma once
#include <filesystem>
#include <math.h>
#include <cmath>
#include <stdlib.h> // NULL, malloc, free, qsort, atoi, atof
#include <cstdint>
#include <cstddef>
#include <stddef.h> // ptrdiff_t, NULL
#include <cassert>
#include <stdio.h> // FILE*, sscanf
#include <stdarg.h> // va_list, va_start, va_end
#include <array>
#include <string>  // memset, memmove, memcpy, strlen, strchr, strcpy, strcmp
#include <string_view>
#include <vector>
#include <memory>
#include <fstream>
#include <assert.h>
#include <ranges>
#include <algorithm>
#include <execution>
#include <ctype.h> // toupper
#include <chrono>
#include <format>
#include <iostream>
//
#define COUNTOF(_ARR) ((int)(sizeof(_ARR) / sizeof(*(_ARR)))) // Size of a static C-style array. Don't use on pointers!
#define UNUSED(_VAR) ((void)(_VAR)) // Used to silence "unused variable warnings". Often useful as asserts may be stripped out from final builds.
#define PESH(_EXPR) #_EXPR
#define PES(_EXPR) IM_STRINGIFY_HELPER(_EXPR) // Preprocessor idiom to stringify e.g. an integer or a macro.
inline constexpr auto no = nullptr;
inline constexpr const char *shh = "";
using c1 = bool;
using cc1 = const bool;
using c8 = char;
using cc8 = const char;
using s8 = signed char;
using cs8 = const signed char;
using u8 = unsigned char;
using cu8 = const unsigned char;
using c16 = short;
using cc16 = const short;
using s16 = signed short;
using cs16 = const signed short;
using u16 = unsigned short;
using cu16 = const unsigned short;
using c32 = int;
using cc32 = const int;
using s32 = int32_t;
using cs32 = const int32_t;
using u32 = unsigned int;
using cu32 = const unsigned int;
using f32 = float;
using cf32 = const float;
using c64 = long;
using cc64 = const long;
using s64 = int64_t;
using cs64 = const int64_t;
using u64 = uint64_t;
using cu64 = const uint64_t;
using f64 = double;
using cf64 = const double;
using f80 = long double;
using cf80 = const long double;
using str = std::string;
using cstr = const std::string;
using strv = std::string_view;
using cstrv = const std::string_view;
template <typename T> constexpr str tstr(T value) { return std::to_string(value); }
template <typename T> constexpr c8 scc8(T value) { return static_cast<c8>(value); }
template <typename T> constexpr c8 rcc8(T value) { return reinterpret_cast<c8>(value); }
template <typename T> constexpr c16 scc16(T value) { return static_cast<c16>(value); }
template <typename T> constexpr c16 rcc16(T value) { return reinterpret_cast<c16>(value); }
template <typename T> constexpr u16 scu16(T value) { return static_cast<u16>(value); }
template <typename T> constexpr u16 rcu16(T value) { return reinterpret_cast<u16>(value); }
template <typename T> constexpr c32 scc32(T value) { return static_cast<c32>(value); }
template <typename T> constexpr c32 rcc32(T value) { return reinterpret_cast<c32>(value); }
template <typename T> constexpr u32 scu32(T value) { return static_cast<u32>(value); }
template <typename T> constexpr u32 rcu32(T value) { return reinterpret_cast<u32>(value); }
template <typename T> constexpr f32 scf32(T value) { return static_cast<f32>(value); }
template <typename T> constexpr f32 rcf32(T value) { return reinterpret_cast<f32>(value); }
template <typename T> constexpr f64 scf64(T value) { return static_cast<f64>(value); } // %ld
template <typename T> constexpr f64 rcf64(T value) { return reinterpret_cast<f64>(value); } // %ld
template <typename T> constexpr u64 scu64(T value) { return static_cast<u64>(value); } // %ld
template <typename T> constexpr u64 rcu64(T value) { return reinterpret_cast<u64>(value); } // %ld
constexpr f32 PI = 3.14159265358979323846f;
constexpr s8 s8_MIN = -128;
constexpr s8 s8_MAX = 127;
constexpr u8 u8_MIN = 0;
constexpr u8 u8_MAX = 255;
constexpr s16 s16_MIN = -32768;
constexpr s16 s16_MAX = 32767;
constexpr u16 u16_MIN = 0;
constexpr u16 u16_MAX = 65535;
constexpr s32 s32_MIN = -2147483646;
constexpr s32 s32_MAX = 2147483647;
constexpr u32 u32_MIN = 0;
constexpr u32 u32_MAX = 4294967295U;
constexpr f32 f32_MIN = 1.17549435082228750796873653722224568e-38F;
constexpr f32 f32_MAX = 3.40282346638528859811704183484516925e+38F;
constexpr f32 f32_EPSILON = 1.192092896e-07F; // ?
constexpr s64 s64_MIN = -9223372036854775806LL;
constexpr s64 s64_MAX = 9223372036854775807LL;
constexpr u64 u64_MIN = 0;
constexpr u64 u64_MAX = 18446744073709551615ULL;
constexpr f80 f80_MAX = 1.7976931348623158e+308; // ?
struct v2 {
    f32 x, y;
    constexpr v2() : x(0.0f), y(0.0f) {}
    constexpr v2(f32 _x, f32 _y) : x(_x), y(_y) {}
    f32 &operator[](size_t idx) { assert(idx == 0 || idx == 1); return (&x)[idx]; }
    f32 operator[](size_t idx) const { assert(idx == 0 || idx == 1); return (&x)[idx]; }
};
using cv2 = const v2;
constexpr v2 operator*(cv2 &a, cf32 b) { return v2(a.x * b, a.y * b); }
constexpr v2 operator*(cf32 a, cv2 &b) { return v2(a * b.x, a * b.y); }
constexpr v2 operator/(cv2 &a, cf32 b) { return v2(a.x / b, a.y / b); }
constexpr v2 operator+(cv2 &a, cv2 &b) { return v2(a.x + b.x, a.y + b.y); }
constexpr v2 operator-(cv2 &a, cv2 &b) { return v2(a.x - b.x, a.y - b.y); }
constexpr v2 operator*(cv2 &a, cv2 &b) { return v2(a.x * b.x, a.y * b.y); }
constexpr v2 operator/(cv2 &a, cv2 &b) { return v2(a.x / b.x, a.y / b.y); }
constexpr v2 operator+(cv2 &a) { return a; }
constexpr v2 operator-(cv2 &a) { return v2(-a.x, -a.y); }
constexpr v2 &operator*=(v2 &a, cf32 b) { a.x *= b; a.y *= b; return a; }
constexpr v2 &operator/=(v2 &a, cf32 b) { a.x /= b; a.y /= b; return a; }
constexpr v2 &operator+=(v2 &a, cv2 &b) { a.x += b.x; a.y += b.y; return a; }
constexpr v2 &operator-=(v2 &a, cv2 &b) { a.x -= b.x; a.y -= b.y; return a; }
constexpr v2 &operator*=(v2 &a, cv2 &b) { a.x *= b.x; a.y *= b.y; return a; }
constexpr v2 &operator/=(v2 &a, cv2 &b) { a.x /= b.x; a.y /= b.y; return a; }
constexpr c1 operator==(cv2 &a, cv2 &b) { return a.x == b.x && a.y == b.y; }
constexpr c1 operator!=(cv2 &a, cv2 &b) { return a.x != b.x || a.y != b.y; }
struct v2i {
    c32 x, y;
    constexpr v2i() : x(0), y(0) {}
    constexpr v2i(c32 _x, c32 _y) : x(_x), y(_y) {}
};
struct v2ih {
    c16 x, y;
    constexpr v2ih() : x(0), y(0) {}
    constexpr v2ih(c16 _x, c16 _y) : x(_x), y(_y) {}
    constexpr explicit v2ih(cv2 &rhs) : x((c16)rhs.x), y((c16)rhs.y) {}
};
struct v3 {
    f32 x, y, z;
    constexpr v3() : x(0.0f), y(0.0f), z(0.0f) {}
    constexpr v3(f32 _x, f32 _y, f32 _z) : x(_x), y(_y), z(_z) {}
    f32 &operator[](size_t idx) { assert(idx == 0 || idx == 1 || idx == 2); return ((f32*)(void*)(c8*)this)[idx]; }
    f32 operator[](size_t idx) const { assert(idx == 0 || idx == 1 || idx == 2); return ((cf32*)(const void*)(const c8*)this)[idx]; }
};
using cv3 = const v3;
constexpr v3 operator*(cv3 &a, cf32 b) { return v3(a.x * b, a.y * b, a.z * b); }
constexpr v3 operator*(cf32 a, cv3 &b) { return v3(a * b.x, a * b.y, a * b.z); }
constexpr v3 operator/(cv3 &a, cf32 b) { return v3(a.x / b, a.y / b, a.z / b); }
constexpr v3 operator+(cv3 &a, cv3 &b) { return v3(a.x + b.x, a.y + b.y, a.z + b.z); }
constexpr v3 operator-(cv3 &a, cv3 &b) { return v3(a.x - b.x, a.y - b.y, a.z - b.z); }
constexpr v3 operator*(cv3 &a, cv3 &b) { return v3(a.x * b.x, a.y * b.y, a.z * b.z); }
constexpr v3 operator/(cv3 &a, cv3 &b) { return v3(a.x / b.x, a.y / b.y, a.z / b.z); }
constexpr v3 operator+(cv3 &a) { return a; }
constexpr v3 operator-(cv3 &a) { return v3(-a.x, -a.y, -a.z); }
constexpr v3 &operator*=(v3 &a, cf32 b) { a.x *= b; a.y *= b; a.z *= b; return a; }
constexpr v3 &operator/=(v3 &a, cf32 b) { a.x /= b; a.y /= b; a.z /= b; return a; }
constexpr v3 &operator+=(v3 &a, cv3 &b) { a.x += b.x; a.y += b.y; a.z += b.z; return a; }
constexpr v3 &operator-=(v3 &a, cv3 &b) { a.x -= b.x; a.y -= b.y; a.z -= b.z; return a; }
constexpr v3 &operator*=(v3 &a, cv3 &b) { a.x *= b.x; a.y *= b.y; a.z *= b.z; return a; }
constexpr v3 &operator/=(v3 &a, cv3 &b) { a.x /= b.x; a.y /= b.y; a.z /= b.z; return a; }
constexpr c1 operator==(cv3 &a, cv3 &b) { return a.x == b.x && a.y == b.y && a.z == b.z; }
constexpr c1 operator!=(cv3 &a, cv3 &b) { return a.x != b.x || a.y != b.y || a.z != b.z; }
struct v3i {
    c32 x, y, z;
    constexpr v3i() : x(0), y(0), z(0) {}
    constexpr v3i(c32 _x, c32 _y, c32 _z) : x(_x), y(_y), z(_z) {}
};
struct v3ih {
    c16 x, y, z;
    constexpr v3ih() : x(0), y(0), z(0) {}
    constexpr v3ih(c16 _x, c16 _y, c16 _z) : x(_x), y(_y), z(_z) {}
    constexpr explicit v3ih(cv3 &rhs) : x((c16)rhs.x), y((c16)rhs.y), z((c16)rhs.z) {}
};
struct v4 {
    f32 x, y, z, w;
    constexpr v4() : x(0.0f), y(0.0f), z(0.0f), w(0.0f) {}
    constexpr v4(f32 _x, f32 _y, f32 _z, f32 _w) : x(_x), y(_y), z(_z), w(_w) {}
    f32 &operator[](size_t idx) { assert(idx == 0 || idx == 1 || idx == 2 || idx == 3); return ((f32*)(void*)(c8*)this)[idx]; }
    f32 operator[](size_t idx) const { assert(idx == 0 || idx == 1 || idx == 2 || idx == 3); return ((cf32*)(const void*)(const c8*)this)[idx]; }
};
using cv4 = const v4;
constexpr v4 operator*(cv4 &a, cf32 b) { return v4(a.x * b, a.y * b, a.z * b, a.w * b); }
constexpr v4 operator*(cf32 a, cv4 &b) { return v4(a * b.x, a * b.y, a * b.z, a * b.w); }
constexpr v4 operator/(cv4 &a, cf32 b) { return v4(a.x / b, a.y / b, a.z / b, a.w / b); }
constexpr v4 operator+(cv4 &a, cv4 &b) { return v4(a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w); }
constexpr v4 operator-(cv4 &a, cv4 &b) { return v4(a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w); }
constexpr v4 operator*(cv4 &a, cv4 &b) { return v4(a.x * b.x, a.y * b.y, a.z * b.z, a.w * b.w); }
constexpr v4 operator/(cv4 &a, cv4 &b) { return v4(a.x / b.x, a.y / b.y, a.z / b.z, a.w / b.w); }
constexpr v4 operator+(cv4 &a) { return a; }
constexpr v4 operator-(cv4 &a) { return v4(-a.x, -a.y, -a.z, -a.w); }
constexpr v4 &operator*=(v4 &a, cf32 b) { a.x *= b; a.y *= b; a.z *= b; a.w *= b; return a; }
constexpr v4 &operator/=(v4 &a, cf32 b) { a.x /= b; a.y /= b; a.z /= b; a.w /= b; return a; }
constexpr v4 &operator+=(v4 &a, cv4 &b) { a.x += b.x; a.y += b.y; a.z += b.z; a.w += b.w; return a; }
constexpr v4 &operator-=(v4 &a, cv4 &b) { a.x -= b.x; a.y -= b.y; a.z -= b.z; a.w -= b.w; return a; }
constexpr v4 &operator*=(v4 &a, cv4 &b) { a.x *= b.x; a.y *= b.y; a.z *= b.z; a.w *= b.w; return a; }
constexpr v4 &operator/=(v4 &a, cv4 &b) { a.x /= b.x; a.y /= b.y; a.z /= b.z; a.w /= b.w; return a; }
constexpr c1 operator==(cv4 &a, cv4 &b) { return a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w; }
constexpr c1 operator!=(cv4 &a, cv4 &b) { return a.x != b.x || a.y != b.y || a.z != b.z || a.w != b.w; }
struct v4i {
    c32 x, y, z, w;
    constexpr v4i() : x(0), y(0), z(0), w(0) {}
    constexpr v4i(c32 _x, c32 _y, c32 _z, c32 _w) : x(_x), y(_y), z(_z), w(_w) {}
};
struct v4ih {
    c16 x, y, z, w;
    constexpr v4ih() : x(0), y(0), z(0), w(0) {}
    constexpr v4ih(c16 _x, short _y, c16 _z, c16 _w) : x(_x), y(_y), z(_z), w(_w) {}
    constexpr explicit v4ih(cv4 &rhs) : x((c16)rhs.x), y((c16)rhs.y), z((c16)rhs.z), w((c16)rhs.w) {}
};
struct m4 {
    f32 data[4][4];
    constexpr m4() : data{} {}
    constexpr explicit m4(f32 diagonal) : data{} { data[0][0] = diagonal; data[1][1] = diagonal; data[2][2] = diagonal; data[3][3] = diagonal; }
    constexpr m4( f32 m00, f32 m01, f32 m02, f32 m03, f32 m10, f32 m11, f32 m12, f32 m13, f32 m20, f32 m21, f32 m22, f32 m23, f32 m30, f32 m31, f32 m32, f32 m33) : data{} {
        data[0][0] = m00, data[0][1] = m01, data[0][2] = m02, data[0][3] = m03;
        data[1][0] = m10, data[1][1] = m11, data[1][2] = m12, data[1][3] = m13;
        data[2][0] = m20, data[2][1] = m21, data[2][2] = m22, data[2][3] = m23;
        data[3][0] = m30, data[3][1] = m31, data[3][2] = m32, data[3][3] = m33;
    }
    constexpr f32 *operator[](size_t i) { return data[i]; }
    constexpr cf32 *operator[](size_t i) const { return data[i]; }
    static constexpr m4 Identity() { return m4(1.0f); }
    static constexpr m4 zero() noexcept { return m4(); }
};
using cm4 = const m4;
constexpr m4 operator*(cm4 &a, cm4 &b) { m4 result; for (u32 row = 0; row < 4; row++) { for (c32 col = 0; col < 4; col++) { result[row][col] = a[row][0] * b[0][col] + a[row][1] * b[1][col] + a[row][2] * b[2][col] + a[row][3] * b[3][col]; } } return result; }
constexpr v4 operator*(cm4 &m, cv4 &v) { return { m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z + m[0][3] * v.w, m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z + m[1][3] * v.w, m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z + m[2][3] * v.w, m[3][0] * v.x + m[3][1] * v.y + m[3][2] * v.z + m[3][3] * v.w}; };
constexpr v4 operator*(cv4 &v, cm4 &m) { return { v.x * m[0][0] + v.y * m[1][0] + v.z * m[2][0] + v.w * m[3][0], v.x * m[0][1] + v.x * m[1][1] + v.y * m[2][1] + v.z * m[3][1], v.x * m[0][2] + v.x * m[1][2] + v.y * m[2][2] + v.z * m[3][2], v.x * m[0][3] + v.x * m[1][3] + v.y * m[2][3] + v.z * m[3][3] }; };
template <typename T> constexpr T vMin(T a, T b) { return (a < b) ? a : b; }
constexpr v2 vMin(cv2 &a, cv2 &b) { return {vMin(a.x, b.x), vMin(a.y, b.y)}; }
template <typename T> constexpr T vMax(T a, T b) { return (a > b) ? a : b; }
constexpr v2 vMax(cv2 &a, cv2 &b) { return {vMax(a.x, b.x), vMax(a.y, b.y)}; }
template <typename T> constexpr T vClamp(T v, T mn, T mx) { return (v < mn) ? mn : (v > mx) ? mx : v; }
struct Util {
    enum Dir : c32 {
        Dir_None = -1,
        Dir_Left = 0,
        Dir_Right = 1,
        Dir_Up = 2,
        Dir_Down = 3,
        Dir_COUNT = 4
    };
};