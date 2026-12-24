#pragma once

#include "Game/Craft.hpp"

// How the constructors of the craft's numbers put them down (AWingLoadData and its like). Every step here is one of the
// game's inline functions: the size of its stack frames shows them.

// Speeds and sizes are 1.3 times rounder numbers.
inline f32 Scaled(f32 x) { return f32(x * 1.3); }
inline f32 GetScale(const CraftData* data) { return data->mScale; }
inline f32 SpeedOf(const CraftData* data, f32 x) { return Scaled(x) * GetScale(data); }

inline f32 GetX018(const CraftData* data) { return data->x018_; }
inline f32 GetX024(const CraftData* data) { return data->x024_; }

inline void SetMinSpeed(CraftData* data, f32 x) { data->mMinSpeed = x; }
inline void SetMaxSpeed(CraftData* data, f32 x) { data->mMaxSpeed = x; }
inline void SetBoostSpeed(CraftData* data, f32 x) { data->mBoostSpeed = x; }
inline void SetX018(CraftData* data, f32 x) { data->x018_ = x; }
inline void SetX01c(CraftData* data, f32 x) { data->x01c_ = x; }
inline void SetX020(CraftData* data, f32 x) { data->x020_ = x; }
inline void SetX024(CraftData* data, f32 x) { data->x024_ = x; }
inline void SetX028(CraftData* data, f32 x) { data->x028_ = x; }
