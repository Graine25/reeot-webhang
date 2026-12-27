# Web Hang

A mod for EdgeOfTimeRecomp's 2.0 update. Click the left stick in the air, and Spider-Man hangs from a web upside down.

| Button | In the hang |
|---|---|
| Left stick | swings |
| Right trigger | swings faster, up to a real web swing |
| X / Y | down / up the web |
| B | shoots webs |
| A | jumps off |
| Left stick click | lets go |

You can change the keys and buttons in **Options > Controls > Configure Buttons**. The rows of the mod are at the end.

## Install

Put the folder `reeot_webhang` from the [latest release](../../releases/latest) into the folder `mods` of the game. The
settings are in **Options > Mods**.

## Build

```powershell
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

To learn how it works, or to make a mod of your own, begin with [src/main.cpp](src/main.cpp).
