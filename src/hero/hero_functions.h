//--------------------------------------------------------------------------------------
// hero_functions.h
//
// Functions of the game that work on a hero. Only hero.cpp uses this file.
//
// HOW TO CALL A FUNCTION OF THE GAME
//      Say once what it takes and what it returns, then call it like any other:
//
//              constexpr reeot::Function<bool(uint32_t)> kIsAbilityUnlocked{
//                  reeot::function::eot_IsAbilityUnlocked};
//
//              if (kIsAbilityUnlocked(31)) { ... }
//
//      Nothing can check the types, so they have to be right:
//      - Numbers and addresses are uint32_t, fractions are float or double.
//      - What the game reads or writes behind a pointer is made of the Big types. A local
//        variable will do: BigVector place = ...; and then &place.
//
//      They can be called from kReeotEventReady on, but not in REEOT_START.
//
// Web Hang, a mod for EdgeOfTimeRecomp's 2.0 update.
//--------------------------------------------------------------------------------------

#pragma once

#include <reeot/reeot.hpp>

namespace hero::call {

using reeot::BigF32;
using reeot::BigVector;
using reeot::Function;

//--------------------------------------------------------------------------------------
// States
//--------------------------------------------------------------------------------------
constexpr Function<void(uint32_t hero, uint32_t state)> kSetNextState{
    reeot::function::eot_BaseHeroSM_SetNextState};
constexpr Function<bool(uint32_t ability)> kIsAbilityUnlocked{
    reeot::function::eot_IsAbilityUnlocked};

//--------------------------------------------------------------------------------------
// Movement
//--------------------------------------------------------------------------------------
constexpr Function<void(double gravity)> kSetOwnGravity{reeot::function::eot_SetOwnGravity};
constexpr Function<void(uint32_t hero)> kUpdateHeight{
    reeot::function::eot_BaseHeroSM_UpdateHeight};
constexpr Function<void(BigVector* way, uint32_t hero, const BigVector* plane, BigF32* amount)>
    kGetStickDirection{reeot::function::eot_BaseHeroSM_GetStickDirection};
constexpr Function<void(uint32_t turn, const BigVector* front, const BigVector* up)> kSetTurn{
    reeot::function::eot_OrientationHelper_SetTarget};
constexpr Function<void(uint32_t turn, double seconds, uint32_t object)> kUpdateTurn{
    reeot::function::eot_OrientationHelper_Update};

//--------------------------------------------------------------------------------------
// Crawl and web swing
//--------------------------------------------------------------------------------------
constexpr Function<uint32_t(uint32_t surface, const BigVector* normal)> kGetCrawlType{
    reeot::function::eot_BaseHeroSM_GetCrawlType};
constexpr Function<void(uint32_t hero, const BigVector* place, const BigVector* normal,
                        uint32_t type, uint32_t)>
    kStartCrawl{reeot::function::eot_BaseHeroSM_StartTransitToCrawl};
constexpr Function<void(uint32_t hero)> kStartCrawlToJump{
    reeot::function::eot_BaseHeroSM_StartCrawlToJump};
constexpr Function<void(uint32_t hero)> kInitSwingPhysics{
    reeot::function::eot_BaseHeroSM_InitSwingPhysics};

//--------------------------------------------------------------------------------------
// Animations, shots and the camera
//--------------------------------------------------------------------------------------
constexpr Function<void(uint32_t animations, uint32_t set, uint32_t animation, uint32_t flags,
                        uint32_t, double blend_time, double, double, double, uint32_t)>
    kPlayAnimation{reeot::function::eot_AnimTreeHelper_Play};
constexpr Function<void(uint32_t shooter)> kStartShot{reeot::function::eot_HeroWebShot_Start};
constexpr Function<void(uint32_t shooter, uint32_t)> kStopShot{
    reeot::function::eot_HeroWebShot_Stop};
constexpr Function<void(uint32_t camera, reeot::Array<BigVector, 3>* directions, uint32_t)>
    kGetCameraDirections{reeot::function::eot_Camera_GetDirections};

}  // namespace hero::call
