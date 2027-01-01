#ifndef SLANG_MATH_SLANG_MATH_HPP
#define SLANG_MATH_SLANG_MATH_HPP

/// slang-math — single umbrella header.
///
/// Include this to get all types and free functions.  Individual headers
/// may also be included à la carte when only a subset is needed.

#include <cstddef>
#include <type_traits>

#include "float2.hpp"
#include "float2x2.hpp"
#include "float3.hpp"
#include "float3x3.hpp"
#include "float4.hpp"
#include "float4x4.hpp"
#include "functions.hpp"
#include "operators.hpp"
#include "quaternion.hpp"
#include "transform.hpp"
#include "uint2.hpp"
#include "uint3.hpp"
#include "uint4.hpp"

/// The layout below is the documented contract of the library (README, Types and Matrix
/// layout): every type is tightly packed with its members in the documented order. The
/// renderers embed these types in GPU structs (`sm::uint4` in Harmonia's `GpuMaterial`,
/// `sm::uint3` in Hyperion's `PhotonLightMedium`), so a size or member offset that changed
/// would silently change those layouts. Every consumer that includes this header checks
/// them; a failing line means the contract changed, not the assert.
static_assert(std::is_trivially_copyable_v<sm::float2> && sizeof(sm::float2) == 8);
static_assert(offsetof(sm::float2, x) == 0 && offsetof(sm::float2, y) == 4);
static_assert(std::is_trivially_copyable_v<sm::float3> && sizeof(sm::float3) == 12);
static_assert(offsetof(sm::float3, x) == 0 && offsetof(sm::float3, y) == 4 && offsetof(sm::float3, z) == 8);
static_assert(std::is_trivially_copyable_v<sm::float4> && sizeof(sm::float4) == 16);
static_assert(offsetof(sm::float4, x) == 0 && offsetof(sm::float4, y) == 4 && offsetof(sm::float4, z) == 8 &&
              offsetof(sm::float4, w) == 12);
static_assert(std::is_trivially_copyable_v<sm::uint2> && sizeof(sm::uint2) == 8);
static_assert(offsetof(sm::uint2, x) == 0 && offsetof(sm::uint2, y) == 4);
static_assert(std::is_trivially_copyable_v<sm::uint3> && sizeof(sm::uint3) == 12);
static_assert(offsetof(sm::uint3, x) == 0 && offsetof(sm::uint3, y) == 4 && offsetof(sm::uint3, z) == 8);
static_assert(std::is_trivially_copyable_v<sm::uint4> && sizeof(sm::uint4) == 16);
static_assert(offsetof(sm::uint4, x) == 0 && offsetof(sm::uint4, y) == 4 && offsetof(sm::uint4, z) == 8 &&
              offsetof(sm::uint4, w) == 12);
static_assert(std::is_trivially_copyable_v<sm::quaternion> && sizeof(sm::quaternion) == 16);
static_assert(offsetof(sm::quaternion, x) == 0 && offsetof(sm::quaternion, y) == 4 &&
              offsetof(sm::quaternion, z) == 8 && offsetof(sm::quaternion, w) == 12);
// Row-major: row i starts at i times the row size.
static_assert(std::is_trivially_copyable_v<sm::float2x2> && sizeof(sm::float2x2) == 16);
static_assert(offsetof(sm::float2x2, rows) == 0 && offsetof(sm::float2x2, rows[1]) == 8);
static_assert(std::is_trivially_copyable_v<sm::float3x3> && sizeof(sm::float3x3) == 36);
static_assert(offsetof(sm::float3x3, rows) == 0 && offsetof(sm::float3x3, rows[1]) == 12 &&
              offsetof(sm::float3x3, rows[2]) == 24);
static_assert(std::is_trivially_copyable_v<sm::float4x4> && sizeof(sm::float4x4) == 64);
static_assert(offsetof(sm::float4x4, rows) == 0 && offsetof(sm::float4x4, rows[1]) == 16 &&
              offsetof(sm::float4x4, rows[3]) == 48);
static_assert(sm::float4::size == 4 && sm::float3x3::size == 3 && sm::uint2::size == 2);

#endif // SLANG_MATH_SLANG_MATH_HPP
