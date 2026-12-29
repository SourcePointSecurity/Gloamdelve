# Rebuilding the 358 Gloamdelve animations

The Windows game already includes its cooked animations. These steps are for developers rebuilding the Unreal project on Windows. Work in a fresh checkout and keep the template, intermediate files and rebuilt clips local. Use your own licensed Unreal Engine 5.9 Third Person template.

## Prepare the project

1. Extract all twelve `Project-art-2.0-*.zip` archives and all seven `Project-sources-2.0-*.zip` archives into the project root. Keep their directory structure. Check that `Ahead/V6/arms/Art/Arms6` contains `SM_HeldBoatPike_Wondrous_HD.fbx` and `SM_HeldHeronLance_Wondrous_HD.fbx` from the repository. The spear fitting pass needs both.
2. From your UE 5.9 Third Person project with the High character resources, use **Asset Actions → Migrate** to bring the mannequin assets and dependencies into Gloamdelve’s `Content` folder. Keep the paths under `/Game/Characters/Mannequins`. The release used `Meshes/SK_Mannequin`, `Meshes/SKM_Manny_Simple` and the 38 sequences listed below.
3. Build the `GloamdelveEditor` Win64 Development target. Close Unreal before running the commandlets. Use PowerShell 7.3+, Python 3.10 with NumPy, SciPy and Pillow, and Blender 5.3 with its FBX add-on. Verify the installation paths in `Tools/unreal_gate.ps1`, `Tools/blender_gate.py` and the `READER` setting in `Tools/aurora_rig_audit.py`. Run each block in order from the project root in the same PowerShell session.

| Under `Mannequins/Anims` | Sequences used by the original project |
| --- | --- |
| `Unarmed` | `MM_Idle`, used for the resting pose |
| `Unarmed/Walk` and `Unarmed/Jog` | Eight directions each |
| `Unarmed/Attack` | `MM_Attack_01` through `03` and `MM_ChargedAttack` |
| `Unarmed/Jump` | `MM_Dash` and `MM_Land` |
| `Rifle` and `Rifle/HitReact` | `MF_Rifle_Idle_ADS` and eight hit reactions |
| `Death` | Six directional falls |

## Build the shared and personal moves

```powershell
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
New-Item -ItemType Directory -Force -Path .\Saved | Out-Null
$env:GLOAM_BODY_ONLY = $null
function Invoke-GloamBodyStep([string]$Step, [string]$Label) {
    $env:GLOAM_BODY_STEPS = $Step
    & .\Tools\unreal_gate.ps1 -Script "$PWD\Tools\ue_bodies.py" -Log "$PWD\Saved\$Label.log" -Limit 3600
    if ($LASTEXITCODE -ne 0) { throw "Unreal failed during $Label" }
}
Invoke-GloamBodyStep 'export' 'PrepareMotion'
if (!(Test-Path .\Art\Bodies\Work\Manny.fbx) -or !(Test-Path .\Art\Bodies\Work\MM_Idle.fbx)) {
    throw 'Check the template paths and Saved\PrepareMotion.log'
}
python -B Tools/blender_gate.py --limit 3600 -- --python-exit-code 7 -P Tools/blender/make_people.py -- clips
python -B Tools/blender_gate.py --limit 3600 -- --python-exit-code 7 -P Tools/blender/coast_moves.py --
python -B Tools/blender_gate.py --limit 3600 -- --python-exit-code 7 -P Tools/blender/aurora_moves.py --
```

The export step reads the mannequin and its animation sequences into `Art/Bodies/Work`. The first Blender script includes `people3_moves.py` and produces 91 shared moves. The next two create 100 and 140 personal moves. Each of 60 heroes gets a ready loop and three attacks. The clip manifests are already included under `Art/Bodies`.

## Fit the weapons

Run these passes once in order. The `--snapshot` options preserve the initial state under `Saved`. Here `--publish` copies verified animations into the local `Art/Bodies` folder. If the pose inputs change, start with fresh staging data.

```powershell
python -B Tools/aurora_poise.py --snapshot --save
python -B Tools/blender_gate.py --limit 3600 -- --python-exit-code 7 -P Tools/blender/aurora_finish.py -- --skip
python -B Tools/aurora_fit_audit.py --publish
python -B Tools/aurora_grip_audit.py
python -B Tools/aurora_palm.py --snapshot --save --seams
python -B Tools/blender_gate.py --limit 3600 -- --python-exit-code 7 -P Tools/blender/aurora_finish.py -- --grip --skip
python -B Tools/aurora_fit_audit.py --grip --publish
python -B Tools/aurora_rig_audit.py
python -B Tools/aurora_contact_audit.py --strict
python -B Tools/aurora_regrip.py --fit --variants
python -B Tools/blender_gate.py --limit 3600 -- --python-exit-code 7 -P Tools/blender/aurora_regrip_export.py --
python -B Tools/aurora_regrip.py --check --publish
```

The last three commands make 27 alternate grip animations for seven weapon families. Both personal fitting passes should verify 240 clips.

## Import and check

The editor command `Gloam.MergeCostumeBones` reads the character meshes, finishes pending asset compilation and verifies every bone before the Python script saves the migrated project skeleton. Run it only in the separate commandlet below with Unreal Editor closed. Keep the template clips unloaded during that pass. The second commandlet imports the 358 clips on the common skeleton and keeps the reference pose.

```powershell
$fbx = @(Get-ChildItem .\Art\Bodies -File -Filter 'A_*.fbx')
if ($fbx.Count -ne 358) { throw "Expected 358 FBX clips, found $($fbx.Count)" }
& .\Tools\unreal_gate.ps1 -Script "$PWD\Tools\ue_skeleton_bones.py" -Log "$PWD\Saved\CostumeBones.log" -More '-AllowCommandletRendering' -Limit 3600
if ($LASTEXITCODE -ne 0) { throw 'Check Saved\CostumeBones.log' }
Invoke-GloamBodyStep 'clips,check' 'ImportMotion'
$env:GLOAM_BODY_STEPS = $null
$assets = @(Get-ChildItem .\Content\Bodies\Clips -File -Filter 'A_*.uasset')
if ($assets.Count -ne 358 -or (Compare-Object $fbx.BaseName $assets.BaseName)) {
    throw 'The imported animation names differ from the FBX files'
}
python -B Tools/aurora_regrip_proof.py --log Saved/ImportMotion.log
python -B Tools/aurora_fallback_audit.py --packages
```

Confirm `358 own clips` in `Saved/ImportMotion.log`. Run `Gloamdelve.Bodies` in Unreal Automation before cooking. The reference files contain 32,302 sampled frames at 60 Hz. The 27 fitted grips have 540 reference distance checks. The rebuild was tested in a separate checkout with the 19 project archives and the 40 template assets listed above. The editor verified 89 skeletal meshes and expanded the local template skeleton from 161 to 264 bones. All 358 clips imported, all 540 grip distance checks passed and the fallback audit found no contact failures in 2,580 frames. The reconstruction checks cover names, bindings and motion. Reimported Unreal package bytes can vary between builds.
