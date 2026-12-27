# Makes the animations of the mod again from the files of the game: takes the clips out, dices them, and
# writes them to animations\ as .glb with an .anim.json beside each. Only needed to begin anew. To change
# one, open its .glb in Blender and build the mod.
#
#   tools\make_animations.ps1 -Data <folder of the game>\Data -Tool <build folder>\modding\pkzanim.exe
#
# -Body shows Spider-Man in the files, else they have simple bones.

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
