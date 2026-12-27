# Web Hang

A mod for reeot, the PC version of *Spider-Man: Edge of Time*. Click the left stick in the air, and Spider-Man hangs from
a web upside down.

| Button | In the hang |
|---|---|
| Left stick | swings |
| Right trigger | swings faster, up to a real web swing |
| X / Y | down / up the web |
| B | shoots webs |
| A | jumps off |
| Left stick click | lets go |

## Install

Put the folder `reeot_webhang` from the [latest release](../../releases/latest) into the folder `mods` of the game. The
settings are in **Options > Mods**.

## Build

Needs CMake, Ninja, a C++ compiler, LLVM and the source of reeot-ssse beside this folder, which is not public yet.

```powershell
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

To learn how it works, or to make a mod of your own, begin with [src/main.cpp](src/main.cpp).
