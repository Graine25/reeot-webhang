#---------------------------------------------------------------------------------------
# make_animations.ps1
#
# Makes the files in the folder animations again from the animations of the game. Only
# needed to begin anew, and it writes over what is there. To change one, open its .glb in
# Blender and build the mod.
#
# HOW TO USE IT
#      tools\make_animations.ps1 -Data <folder of the game>\Data -Tool <pkzanim.exe>
#
#      -Data  Folder with the packages of the game (.pkz)
#      -Tool  A build of the mod makes it: build\modding\pkzanim.exe
#      -Out   Another folder than animations
#      -Body  Shows Spider-Man in the files, else they have simple bones
#
# HOW IT WORKS
#      pkzanim is the animation tool of PKZLib. For each clip it runs twice:
#      1) export  Takes the clip out of a package of the game, as a .glb
#      2) edit    Turns or cuts it, and gives it a name of its own
#
#      The build of the mod then puts them into a package again, with pkzanim import.
#
# HOW TO ADD A CLIP
#      Add an entry to $clips below. pkzanim list shows the numbers in a package:
#
#              @{ Name = 'MyMod_Wave'          # The new name, also of the file
#                 Package = 'BaseHero'         # Where the game has it, without .pkz
#                 Clip = '0x23FAAEA4'          # Its number
#                 Steps = '--cut', '0', '1' }  # What to do with it: its first second
#
# Web Hang, a mod for EdgeOfTimeRecomp's 2.0 update.
#---------------------------------------------------------------------------------------

param(
  [Parameter(Mandatory)] [string] $Data,
  [Parameter(Mandatory)] [string] $Tool,
  [string] $Out = "$PSScriptRoot\..\animations",
  [switch] $Body
)
$ErrorActionPreference = 'Stop'

function Invoke-Tool {
  & $Tool @args
  if ($LASTEXITCODE -ne 0) { throw "pkzanim failed: $args" }
}

$clips = @(
  # The hang of the game, upside down on the web. There he looks to his back: the front of the model is
  # the side with his shoulder blades. The game turns the front to the enemy for a shot, so he would show
  # his back to him. So the pose gets half a turn. He begins and ends upright, where the front is his own.
  @{ Name = 'WebHang_In'; Package = 'BaseHero'; Clip = '0x1B87015C'       # SM_Web_Air_Idle#In
     Steps = '--turn', 'Ctrl_Master', 'y', '0', '180' }
  @{ Name = 'WebHang_Loop'; Package = 'BaseHero'; Clip = '0xDB9DC9D5'     # SM_Web_Air_Idle#Anim
     Steps = '--turn', 'Ctrl_Master', 'y', '180', '180' }
  @{ Name = 'WebHang_Out'; Package = 'BaseHero'; Clip = '0x5A047951'      # SM_Web_Air_Idle#Out
     Steps = '--turn', 'Ctrl_Master', 'y', '180', '0' }
  # The free arm of the shot in a web swing. All other bones are cut away, so they go on with the hang.
  @{ Name = 'WebHang_Shot_Amazing'; Package = 'BaseAmazing'; Clip = '0x70339264'  # SMA_WebShot_Web_SwingWebShot
     Model = 'SpiderManAmazing[Hi]'; Steps = '--keep', 'Bone_Shoulder_L+' }
  @{ Name = 'WebHang_Shot_2099'; Package = 'Base2099'; Clip = '0x9F4482EC'        # SM99_...
     Model = 'SpiderMan2099[Hi]'; Steps = '--keep', 'Bone_Shoulder_L+' }
)

New-Item -ItemType Directory -Force $Out | Out-Null
$whole = Join-Path ([IO.Path]::GetTempPath()) "webhang_$PID"
New-Item -ItemType Directory $whole | Out-Null
try {
  foreach ($clip in $clips) {
    $show = @()
    if ($Body) {
      $model = if ($clip.Model) { $clip.Model } else { 'SpiderManAmazing[Hi]' }
      $show = '--body', "$Data\BaseGameplay.pkz", $model
    }
    $taken = "$whole\$($clip.Name).glb"
    Invoke-Tool export "$Data\$($clip.Package).pkz" $clip.Clip $taken @show
    $steps = $clip.Steps
    Invoke-Tool edit $taken "$Out\$($clip.Name).glb" @steps --name $clip.Name
  }
} finally {
  Remove-Item -Recurse -Force $whole
}
