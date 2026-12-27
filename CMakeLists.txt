#---------------------------------------------------------------------------------------
# CMakeLists.txt
#
# Builds Web Hang into the folder <build>/mods/reeot_webhang.
#
# WHAT HAPPENS IN A BUILD
#      src/*.cpp         clang makes one WebAssembly file of them: reeot_webhang.wasm
#      animations/*.glb  pkzanim makes one package of the game of them
#      content/          mod.toml, and whatever else you put there
#      all together      reeot_pack writes reeot_webhang.pkz, with mod.toml beside it
#
#      pkzanim and reeot_pack stand on PKZLib, which knows the packages of the game.
#
# HOW TO USE IT
#      cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
#      cmake --build build
#
#      -DREEOT_DIR=<folder>       The source of the game with its modding kit
#      -DREEOT_MODS_DIR=<folder>  The folder `mods` of your game. Every build then copies
#                                 the mod there
#
# Web Hang, a mod for EdgeOfTimeRecomp's 2.0 update.
#---------------------------------------------------------------------------------------

cmake_minimum_required(VERSION 3.25)
project(reeot_webhang LANGUAGES C CXX)

set(REEOT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../reeot-ssse" CACHE PATH
    "The source of the game")
if (NOT EXISTS "${REEOT_DIR}/modding/CMakeLists.txt")
  message(FATAL_ERROR "Set REEOT_DIR to the source of the game, which has the modding kit")
endif ()
if (NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif ()

# The modding kit: its tools, the headers <reeot/...> and reeot_add_mod()
add_subdirectory("${REEOT_DIR}/modding" modding)

#---------------------------------------------------------------------------------------
# Name: reeot_add_mod()
# Desc: Makes a mod. The first word is its id, the same as in content/mod.toml.
#
#       SOURCES     - All .cpp files. They are compiled as one, in this order. main.cpp
#                     comes last, because REEOT_START needs what is above it
#       ANIMATIONS  - Files .glb, each with its .anim.json beside it
#
#       A mod without code or animations leaves these out. More options are at the top of
#       modding/cmake/ReeotMod.cmake.
#---------------------------------------------------------------------------------------
file(GLOB animations CONFIGURE_DEPENDS animations/*.glb)
reeot_add_mod(
  reeot_webhang
  SOURCES
    src/settings.cpp
    src/controls.cpp
    src/animation/hang_poses.cpp
    src/hero/hero.cpp
    src/ceiling.cpp
    src/pendulum.cpp
    src/transitions.cpp
    src/hang.cpp
    src/hooks.cpp
    src/main.cpp
  ANIMATIONS ${animations}
)
