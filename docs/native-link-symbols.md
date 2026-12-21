# Native Link Unresolved Symbols & Substitutes (#27)

> Generated from `engine/functions.csv`, `engine/native-evidence.json`, `engine/triage.json`, `engine/link-callers.json`, and `src/game/*.cpp` by `contribute/tools/native_link_table.py`.
> Re-run `python -B contribute/tools/native_link_table.py --write` after matching, triaging, or stubbing symbols; CI checks this file for drift.

## Link Readiness Overview

| Path / Substitute | Entries | Mapped Bytes | Status |
| :--- | ---: | ---: | :--- |
| **Reconstructed (`matching`)** | 3,976 / 10,930 | 405,427 / 2,935,679 | Runs reconstructed C/C++ (includes 510 Lua 4.0 runtime functions) |
| original code | 6,723 | 2,409,617 | Unresolved — requires substitute or native match |
| stub (LUA_FUNCTION_TODO) | 158 | 103,784 | Unresolved — requires substitute or native match |
| stub (LUA_FUNCTION_NOSTACK_TODO) | 12 | 14,886 | Unresolved — requires substitute or native match |
| static CRT | 16 | 1,695 | Unresolved — requires substitute or native match |
| DLL import | 45 | 270 | Unresolved — requires substitute or native match |

## Unresolved Breakdown by Owning Issue

| Owning Issue | Subsystem Queue | Unresolved Entries | Mapped Bytes |
| :--- | :--- | ---: | ---: |
| #22 | Unclassified | 3,491 | 762,949 |
| #23 | UI | 859 | 407,694 |
| #13 | Rendering | 770 | 383,051 |
| #11 | Entities | 460 | 273,886 |
| #8 | Scripts | 312 | 164,459 |
| #20 | Boundary review | 7 | 135,921 |
| #15 | Input and saves | 264 | 114,343 |
| #7 | Animation | 161 | 108,223 |
| #12 | Physics | 221 | 78,010 |
| #9 | Resources | 165 | 48,801 |
| #14 | Audio | 136 | 35,909 |
| #10 | Meshes | 46 | 13,377 |
| #21 | Imports and runtime | 61 | 1,965 |
| #6 | Dispatcher | 1 | 1,664 |

## Named Unresolved Symbols (237 entries)

Every named unmatched symbol currently referenced in `engine/functions.csv` or stubbed in `src/game/*.cpp`:

| Address | Symbol | Bytes | Callers | Current Substitute | Owning Issue |
| :--- | :--- | ---: | :--- | :--- | :--- |
| `0x004130b0` | `Vector3::operator+=` | 67 | 124 (ApplyVelocity_impl) | original code | #11 (Entities) |
| `0x004135c0` | `operator*(float, const Vector3 &)` | 74 | 160 (FindPathToEntity_impl, FindPathToPosition_impl, FindTrajectory_impl) | original code | #11 (Entities) |
| `0x004137f0` | `EMatrix::TransformVector` | 169 | 67 (GetHeadForwardVector_impl, LoadCameraPath_impl) | original code | #11 (Entities) |
| `0x00418a10` | `Vector3::Cross` | 127 | 86 (CrossProduct_impl, RotateTowards3D, Spline_GetRight_impl) | original code | #11 (Entities) |
| `0x00434400` | `AddLineCollision_impl` | 364 | 1 (AddLineCollision) | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x00434710` | `CreateTightropeCollision_impl` | 1,024 | 1 (CreateTightropeCollision) | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x00434b70` | `Spline_AddSkip_impl` | 316 | 1 (Spline_AddSkip) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x00434ef0` | `Spline_GetRight_impl` | 274 | 1 (Spline_GetRight) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x00435070` | `Spline_FindClosestTo_impl` | 385 | 1 (Spline_FindClosestTo) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x00435260` | `Spline_FindClosest_impl` | 529 | 1 (Spline_FindClosest) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x0056bf50` | `PointVisibleFromCamera_impl` | 305 | 1 (PointVisibleFromCamera) | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x0056c0f0` | `EntityVisibleFromCamera_impl` | 347 | 1 (EntityVisibleFromCamera) | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x0056d660` | `SetChaseCameraAzimuth_impl` | 300 | 1 (SetChaseCameraAzimuth) | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x0056e710` | `CreateCameraPath_impl` | 1,961 | 1 (CreateCameraPath) | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x0056ef20` | `LoadCameraPath_impl` | 1,751 | 1 (LoadCameraPath) | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x0056f700` | `RunCameraPath` | 651 | 0 (Lua reg in `src/game/camera_lua.cpp`) | stub (LUA_FUNCTION_NOSTACK_TODO) | #13 (Rendering) |
| `0x00570510` | `DrawLine_impl` | 365 | 1 (DrawLine) | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x005706e0` | `DrawSphere_impl` | 295 | 1 (DrawSphere) | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x00570870` | `DrawText_impl` | 265 | 1 (DrawText) | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005709e0` | `DrawCircle_impl` | 790 | 1 (DrawCircle) | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x00570d60` | `DrawCylinder_impl` | 859 | 1 (DrawCylinder) | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x00571120` | `DebugDumpCollisionMem_impl` | 221 | 1 (DebugDumpCollisionMem) | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x00571bf0` | `DebugResetRaz_impl` | 277 | 1 (DebugResetRaz) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x00571f70` | `DumpSkeletonInfo_impl` | 208 | 1 (DumpSkeletonInfo) | stub (LUA_FUNCTION_TODO) | #7 (Animation) |
| `0x00572220` | `DebugHookVars_impl` | 5,724 | 1 (DebugHookVars) | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x005739b0` | `TestBitfields_impl` | 536 | 1 (TestBitfields) | stub (LUA_FUNCTION_TODO) | #15 (Input and saves) |
| `0x00573d40` | `SetTriCache_impl` | 247 | 1 (SetTriCache) | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x00574280` | `DebugDumpMemory_impl` | 114 | 1 (DebugDumpMemory) | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x00575410` | `FragDebug_CanSee_impl` | 306 | 1 (FragDebug_CanSee) | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x00575720` | `SetPCDisplayOptions_impl` | 456 | 1 (SetPCDisplayOptions) | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x005762a0` | `SetupWaterTextures_impl` | 465 | 1 (SetupWaterTextures) | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x0057b1c0` | `LPEDrawWaveyCircle_impl` | 529 | 1 (LPEDrawWaveyCircle) | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x0057b440` | `LPEDrawWaveyEllipse_impl` | 563 | 1 (LPEDrawWaveyEllipse) | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x0057b6e0` | `LPEDrawWaveyHelix_impl` | 803 | 1 (LPEDrawWaveyHelix) | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x0057c050` | `LPEDrawWaveySkeleton_impl` | 544 | 1 (LPEDrawWaveySkeleton) | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x0057c2d0` | `LPEDrawWaveyCurve_impl` | 738 | 1 (LPEDrawWaveyCurve) | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x0057ca40` | `PESetDistribution_impl` | 4,277 | 1 (PESetDistribution) | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x0057ec10` | `PESetGlare_impl` | 343 | 1 (PESetGlare) | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x00582b70` | `FindPathToEntity_impl` | 1,610 | 1 (FindPathToEntity) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x00583950` | `FindPathToPosition_impl` | 1,794 | 1 (FindPathToPosition) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005840c0` | `IsPositionOnPath_impl` | 331 | 1 (IsPositionOnPath) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x00584520` | `IsEntityOnPath_impl` | 361 | 1 (IsEntityOnPath) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005846f0` | `IsPathToEntitySolid_impl` | 1,042 | 1 (IsPathToEntitySolid) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x00584b70` | `IsPathToPositionSolid_impl` | 1,087 | 1 (IsPathToPositionSolid) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x00585010` | `GetPathInfo_impl` | 1,113 | 1 (GetPathInfo) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005854d0` | `SlerpVectors_impl` | 443 | 1 (SlerpVectors) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005856f0` | `RegisterNavLink_impl` | 1,065 | 1 (RegisterNavLink) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x00585b80` | `ConnectNavLinks_impl` | 392 | 1 (ConnectNavLinks) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x00585d70` | `DisconnectNavLink_impl` | 346 | 1 (DisconnectNavLink) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005861e0` | `RegisterNavObstacle_impl` | 898 | 1 (RegisterNavObstacle) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005865d0` | `DeregisterNavObstacle_impl` | 462 | 1 (DeregisterNavObstacle) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x00586800` | `ListNavObstacles_impl` | 267 | 1 (ListNavObstacles) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x00586970` | `RenderReachable_impl` | 286 | 1 (RenderReachable) | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x00586c70` | `CheckForCollision_impl` | 822 | 1 (CheckForCollision) | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x00587010` | `MultiCheckCollision_impl` | 1,118 | 1 (MultiCheckCollision) | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x005874d0` | `SetSwitchableCollisionEnable_impl` | 270 | 1 (SetSwitchableCollisionEnable) | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x00587640` | `SnapEntityToGround_impl` | 694 | 1 (SnapEntityToGround) | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x00587960` | `GetEntityGround_impl` | 151 | 1 (GetEntityGround) | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x00588310` | `SetEntityCollideCylinder_impl` | 306 | 1 (SetEntityCollideCylinder) | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x005884b0` | `SetEntityCollideSphere_impl` | 854 | 1 (SetEntityCollideSphere) | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x00588e70` | `SetPhysicsState_impl` | 278 | 1 (SetPhysicsState) | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x00588ff0` | `GetPhysicsState_impl` | 257 | 1 (GetPhysicsState) | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x00589880` | `CubeGravityForAll_impl` | 376 | 1 (CubeGravityForAll) | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x00589a60` | `GetPhysicsConstant_impl` | 162 | 1 (GetPhysicsConstant) | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x00589b70` | `SetMass_impl` | 159 | 1 (SetMass) | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x00589ed0` | `Rail_ShowClosestPoints_impl` | 352 | 1 (Rail_ShowClosestPoints) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x0058a090` | `PrecomputeTrajectory_impl` | 1,079 | 1 (PrecomputeTrajectory) | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x0058d680` | `CreateTKClaw_impl` | 533 | 1 (CreateTKClaw) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x0058ff20` | `SetVolumeFogColor_impl` | 426 | 1 (SetVolumeFogColor) | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x00590810` | `SetShadowColor_impl` | 400 | 1 (SetShadowColor) | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x00591020` | `SetLightRigBoost_impl` | 365 | 1 (SetLightRigBoost) | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x00591590` | `SetGlareColor_impl` | 411 | 1 (SetGlareColor) | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x005918e0` | `SetMotionBlurInput_impl` | 382 | 1 (SetMotionBlurInput) | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x00592320` | `RenderSpline_impl` | 640 | 1 (RenderSpline) | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x005927d0` | `RenderLightTrail_impl` | 1,054 | 1 (RenderLightTrail) | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x005931b0` | `PlayVideo_impl` | 550 | 1 (PlayVideo) | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x00593bf0` | `SetEntityColor_impl` | 422 | 1 (SetEntityColor) | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x005943d0` | `SetEntityAura_impl` | 392 | 1 (SetEntityAura) | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x00594790` | `SetEntitySolidColor_impl` | 409 | 1 (SetEntitySolidColor) | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x00595500` | `SetLightColor_impl` | 537 | 1 (SetLightColor) | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x005980d0` | `PlaySoundWithBabble` | 2,099 | 0 (Lua reg in `src/game/sound_lua.cpp`) | stub (LUA_FUNCTION_NOSTACK_TODO) | #14 (Audio) |
| `0x0059f110` | `SplineSetValues_impl` | 438 | 1 (SplineSetValues) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005a0030` | `Trigger_GetListeners_impl` | 185 | 1 (Trigger_GetListeners) | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x005a0e40` | `TriggerOBB_SetExtent_impl` | 482 | 1 (TriggerOBB_SetExtent) | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x005a1090` | `TriggerMesh_New_impl` | 714 | 1 (TriggerMesh_New) | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x005a1500` | `GetTriggerVolumeBounds_impl` | 312 | 1 (GetTriggerVolumeBounds) | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x005a1860` | `RegisterTriggerVolume_impl` | 326 | 1 (RegisterTriggerVolume) | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x005a1a10` | `UnregisterTriggerVolume_impl` | 280 | 1 (UnregisterTriggerVolume) | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x005a1c40` | `SayLine` | 3,070 | 0 (Lua reg in `src/game/dialog_lua.cpp`) | stub (LUA_FUNCTION_NOSTACK_TODO) | #14 (Audio) |
| `0x005a2cc0` | `SetMeshSayLineParams_impl` | 522 | 1 (SetMeshSayLineParams) | stub (LUA_FUNCTION_TODO) | #14 (Audio) |
| `0x005a3130` | `SetPrintMessageParams_impl` | 536 | 1 (SetPrintMessageParams) | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005a34d0` | `PrintMessage` | 1,465 | 0 (Lua reg in `src/game/dialog_lua.cpp`) | stub (LUA_FUNCTION_NOSTACK_TODO) | #23 (UI) |
| `0x005a4230` | `DisplayText3_impl` | 1,176 | 1 (DisplayText3) | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005a4730` | `AdjustColor3_impl` | 257 | 1 (AdjustColor3) | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x005a4c90` | `DrawStringWorldSpace_impl` | 402 | 1 (DrawStringWorldSpace) | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x005a4e90` | `DisplayText_impl` | 2,346 | 1 (DisplayText) | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005a5ae0` | `AdjustTextLine_impl` | 1,575 | 1 (AdjustTextLine) | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005a6350` | `CollectiblePickedUp_impl` | 514 | 1 (CollectiblePickedUp) | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005a6af0` | `UI_AddFigment_impl` | 373 | 1 (UI_AddFigment) | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005a6dc0` | `RecordControllerInput_impl` | 358 | 1 (RecordControllerInput) | stub (LUA_FUNCTION_TODO) | #15 (Input and saves) |
| `0x005a77c0` | `Add2DLine_impl` | 466 | 1 (Add2DLine) | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005a7ac0` | `Draw2DLine_impl` | 385 | 1 (Draw2DLine) | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005a7cb0` | `AddSprite_impl` | 415 | 1 (AddSprite) | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005a7eb0` | `AddSpriteHandle_impl` | 1,124 | 1 (AddSpriteHandle) | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005a8380` | `SpriteAdjust_impl` | 1,511 | 1 (SpriteAdjust) | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005a8e20` | `RegisterCollectible_impl` | 484 | 1 (RegisterCollectible) | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005a9070` | `DialogChoiceAddOatmealTextures_impl` | 402 | 1 (DialogChoiceAddOatmealTextures) | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005a9210` | `DialogChoiceBubble` | 1,069 | 0 (Lua reg in `src/game/dialog_lua.cpp`) | stub (LUA_FUNCTION_NOSTACK_TODO) | #23 (UI) |
| `0x005a96a0` | `DialogChoiceSetLineColor_impl` | 327 | 1 (DialogChoiceSetLineColor) | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005a9a70` | `SetDialogBubbleFontColors_impl` | 457 | 1 (SetDialogBubbleFontColors) | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005a9dd0` | `JournalAddGoal_impl` | 388 | 1 (JournalAddGoal) | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005aa3d0` | `JournalAddMovie_impl` | 451 | 1 (JournalAddMovie) | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005ab660` | `SetQuickMenuTextColor_impl` | 248 | 1 (SetQuickMenuTextColor) | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005ab8b0` | `AddTutorialBox_impl` | 408 | 1 (AddTutorialBox) | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005abc20` | `AddMapLabel_impl` | 572 | 1 (AddMapLabel) | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005abec0` | `CollectibleToJournalDisplay_impl` | 322 | 1 (CollectibleToJournalDisplay) | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005adf50` | `AddCreditsTextToMesh_impl` | 586 | 1 (AddCreditsTextToMesh) | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005ae200` | `SetCreditsText_impl` | 561 | 1 (SetCreditsText) | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005ae630` | `GetStringDims_impl` | 731 | 1 (GetStringDims) | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005aee20` | `AddFontTexturedMesh_impl` | 528 | 1 (AddFontTexturedMesh) | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005b0ce0` | `AttachInventoryEntityToPlayer_impl` | 692 | 1 (AttachInventoryEntityToPlayer) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005b13b0` | `AttachKnapsackToPlayer_impl` | 370 | 1 (AttachKnapsackToPlayer) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005b1690` | `GetBoneWorldPosition_impl` | 585 | 2 (GetBoneWorldPosition, GetJointWorldPos_impl) | stub (LUA_FUNCTION_TODO) | #7 (Animation) |
| `0x005b1a80` | `RotateTowards2D` | 1,147 | 0 (Lua reg in `src/game/script_lua.cpp`) | stub (LUA_FUNCTION_NOSTACK_TODO) | #11 (Entities) |
| `0x005b1f00` | `RotateTowards3D` | 1,256 | 0 (Lua reg in `src/game/script_lua.cpp`) | stub (LUA_FUNCTION_NOSTACK_TODO) | #11 (Entities) |
| `0x005b2450` | `GetEntityOrientationVector_impl` | 307 | 1 (GetEntityOrientationVector) | original code | #11 (Entities) |
| `0x005b2bb0` | `RotateEntityY_impl` | 1,029 | 1 (RotateEntityY) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005b3400` | `VectorToEuler_impl` | 689 | 1 (VectorToEuler) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005b3c10` | `GetAngleBetween_impl` | 430 | 1 (GetAngleBetween) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005b3e20` | `GetAxisAngleBetween_impl` | 484 | 1 (GetAxisAngleBetween) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005b4070` | `RotateLike_impl` | 476 | 1 (RotateLike) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005b42b0` | `MathRotateY_impl` | 382 | 1 (MathRotateY) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005b4490` | `ApplyOrientation_impl` | 576 | 1 (ApplyOrientation) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005b4730` | `InvertOrientation_impl` | 364 | 1 (InvertOrientation) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005b50b0` | `ShootEntityAtTarget_impl` | 920 | 1 (ShootEntityAtTarget) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005b54b0` | `LaunchEntity_impl` | 636 | 1 (LaunchEntity) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005b5790` | `FindTrajectory_impl` | 1,841 | 1 (FindTrajectory) | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x005b6fa0` | `SetMeshLookAtParams_impl` | 331 | 1 (SetMeshLookAtParams) | original code | #10 (Meshes) |
| `0x005b73b0` | `GetHeadForwardVector_impl` | 435 | 1 (GetHeadForwardVector) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005b7eb0` | `SpawnScript_impl` | 2,207 | 1 (SpawnScript) | stub (LUA_FUNCTION_TODO) | #8 (Scripts) |
| `0x005b8930` | `SendMessageEx_impl` | 679 | 1 (SendMessageEx) | stub (LUA_FUNCTION_TODO) | #8 (Scripts) |
| `0x005b8f20` | `FindScriptObject_impl` | 429 | 1 (FindScriptObject) | stub (LUA_FUNCTION_TODO) | #8 (Scripts) |
| `0x005b9d10` | `FindNearestEntity_impl` | 1,181 | 1 (FindNearestEntity) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005ba7d0` | `ForEachEntityInRadius` | 1,228 | 0 (Lua reg in `src/game/script_lua.cpp`) | stub (LUA_FUNCTION_NOSTACK_TODO) | #11 (Entities) |
| `0x005baca0` | `foreach_entity` | 1,427 | 0 (Lua reg in `src/game/script_lua.cpp`) | stub (LUA_FUNCTION_NOSTACK_TODO) | #11 (Entities) |
| `0x005bb2f0` | `foreach_lso` | 451 | 0 (Lua reg in `src/game/script_lua.cpp`) | stub (LUA_FUNCTION_NOSTACK_TODO) | #11 (Entities) |
| `0x005bb4c0` | `foreach_entity_unsafe` | 585 | 0 (Lua reg in `src/game/script_lua.cpp`) | stub (LUA_FUNCTION_NOSTACK_TODO) | #11 (Entities) |
| `0x005bc710` | `XSayLine_impl` | 386 | 1 (XSayLine) | stub (LUA_FUNCTION_TODO) | #14 (Audio) |
| `0x005bca70` | `SetSkeletonScale_impl` | 423 | 1 (SetSkeletonScale) | stub (LUA_FUNCTION_TODO) | #7 (Animation) |
| `0x005bf2a0` | `FadeToColor_impl` | 889 | 1 (FadeToColor) | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x005bf680` | `MakeDialogFile_impl` | 961 | 1 (MakeDialogFile) | stub (LUA_FUNCTION_TODO) | #9 (Resources) |
| `0x005bfbb0` | `LoadBlendAnim_impl` | 581 | 1 (LoadBlendAnim) | stub (LUA_FUNCTION_TODO) | #7 (Animation) |
| `0x005c17c0` | `GetOrientation_impl` | 509 | 1 (GetOrientation) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005c2a40` | `LoadMesh_impl` | 437 | 1 (LoadMesh) | stub (LUA_FUNCTION_TODO) | #10 (Meshes) |
| `0x005c2c60` | `LoadWorldMesh_impl` | 657 | 1 (LoadWorldMesh) | stub (LUA_FUNCTION_TODO) | #10 (Meshes) |
| `0x005c2f60` | `SetWorldMeshActive_impl` | 543 | 1 (SetWorldMeshActive) | stub (LUA_FUNCTION_TODO) | #10 (Meshes) |
| `0x005c31e0` | `DebugDumpDomainEntities_impl` | 480 | 1 (DebugDumpDomainEntities) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005c3520` | `LoadAnim_impl` | 521 | 1 (LoadAnim) | stub (LUA_FUNCTION_TODO) | #7 (Animation) |
| `0x005c3a20` | `LoadPriorityAnim_impl` | 455 | 1 (LoadPriorityAnim) | stub (LUA_FUNCTION_TODO) | #7 (Animation) |
| `0x005c3f20` | `IsPlayingAnim_impl` | 541 | 1 (IsPlayingAnim) | stub (LUA_FUNCTION_TODO) | #7 (Animation) |
| `0x005c41a0` | `GetAnimCompletion_impl` | 633 | 1 (GetAnimCompletion) | stub (LUA_FUNCTION_TODO) | #7 (Animation) |
| `0x005c4480` | `SetAnimCompletion_impl` | 551 | 1 (SetAnimCompletion) | stub (LUA_FUNCTION_TODO) | #7 (Animation) |
| `0x005c4710` | `GetCurrentAnimName_impl` | 351 | 1 (GetCurrentAnimName) | stub (LUA_FUNCTION_TODO) | #7 (Animation) |
| `0x005c4c70` | `CreateObject_impl` | 463 | 1 (CreateObject) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005c4fa0` | `GetDirectoryListing_impl` | 330 | 1 (GetDirectoryListing) | stub (LUA_FUNCTION_TODO) | #9 (Resources) |
| `0x005c50f0` | `DoFileDirectory` | 438 | 0 (Lua reg in `src/game/script_lua.cpp`) | stub (LUA_FUNCTION_NOSTACK_TODO) | #9 (Resources) |
| `0x005c5850` | `AttachDecal_impl` | 1,697 | 1 (AttachDecal) | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x005c6aa0` | `EvaluateCurve_impl` | 753 | 1 (EvaluateCurve) | stub (LUA_FUNCTION_TODO) | #8 (Scripts) |
| `0x005c6e70` | `NudgeTowardPosition_impl` | 1,255 | 1 (NudgeTowardPosition) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005c7ec0` | `NativeMulQuatVec_impl` | 319 | 1 (NativeMulQuatVec) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005ca370` | `RotateBraintank_impl` | 437 | 1 (RotateBraintank) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005ed9d0` | `MoverAddSpring_impl` | 788 | 1 (MoverAddSpring) | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x005edeb0` | `MoverAddTorqueSpring_impl` | 1,030 | 1 (MoverAddTorqueSpring) | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x005ee6d0` | `MoverAddWaterSpring_impl` | 423 | 1 (MoverAddWaterSpring) | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x005ee8e0` | `RelativeRazPos_impl` | 144 | 1 (RelativeRazPos) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005f2920` | `PlayerGetSuckStatus_LLLL_impl` | 283 | 1 (PlayerGetSuckStatus_LLLL) | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x006eb98e` | `dinput8.dll!DirectInput8Create` | 6 | 1 (unnamed) | DLL import | #21 (Imports and runtime) |
| `0x006eccd0` | `d3d9.dll!Direct3DCreate9` | 6 | 1 (unnamed) | DLL import | #21 (Imports and runtime) |
| `0x006eccd6` | `d3dx9_40.dll!D3DXSaveSurfaceToFileA` | 6 | 1 (unnamed) | DLL import | #21 (Imports and runtime) |
| `0x006eccdc` | `d3dx9_40.dll!D3DXAssembleShader` | 6 | 2 (unnamed) | DLL import | #21 (Imports and runtime) |
| `0x006ecce2` | `d3dx9_40.dll!D3DXCreateBuffer` | 6 | 2 (unnamed) | DLL import | #21 (Imports and runtime) |
| `0x006ecce8` | `d3dx9_40.dll!D3DXCompileShader` | 6 | 1 (unnamed) | DLL import | #21 (Imports and runtime) |
| `0x006eccee` | `d3dx9_40.dll!D3DXGetShaderConstantTable` | 6 | 1 (unnamed) | DLL import | #21 (Imports and runtime) |
| `0x006eccf4` | `d3dx9_40.dll!D3DXFilterTexture` | 6 | 1 (unnamed) | DLL import | #21 (Imports and runtime) |
| `0x006eccfa` | `d3dx9_40.dll!D3DXMatrixLookAtRH` | 6 | 1 (unnamed) | DLL import | #21 (Imports and runtime) |
| `0x006ecd00` | `d3dx9_40.dll!D3DXMatrixPerspectiveFovRH` | 6 | 1 (unnamed) | DLL import | #21 (Imports and runtime) |
| `0x006ecd06` | `d3dx9_40.dll!D3DXMatrixOrthoRH` | 6 | 1 (unnamed) | DLL import | #21 (Imports and runtime) |
| `0x006ecd0c` | `d3dx9_40.dll!D3DXMatrixReflect` | 6 | 1 (unnamed) | DLL import | #21 (Imports and runtime) |
| `0x006ecd12` | `d3dx9_40.dll!D3DXMatrixRotationQuaternion` | 6 | 3 (unnamed) | DLL import | #21 (Imports and runtime) |
| `0x006ecd18` | `d3dx9_40.dll!D3DXMatrixInverse` | 6 | 1 (unnamed) | DLL import | #21 (Imports and runtime) |
| `0x006ecd1e` | `d3dx9_40.dll!D3DXVec4Transform` | 6 | 1 (unnamed) | DLL import | #21 (Imports and runtime) |
| `0x006ecd24` | `d3dx9_40.dll!D3DXQuaternionMultiply` | 6 | 1 (unnamed) | DLL import | #21 (Imports and runtime) |
| `0x006ecd2a` | `d3dx9_40.dll!D3DXQuaternionRotationMatrix` | 6 | 1 (unnamed) | DLL import | #21 (Imports and runtime) |
| `0x006ecd36` | `dsound.dll!ord_1` | 6 | 1 (unnamed) | DLL import | #21 (Imports and runtime) |
| `0x006ecd7e` | `isactwin.dll!ord_2` | 6 | 1 (unnamed) | DLL import | #21 (Imports and runtime) |
| `0x006ecd84` | `audiodrv.dll!ord_3` | 6 | 1 (unnamed) | DLL import | #21 (Imports and runtime) |
| `0x006ecd8a` | `xinput1_3.dll!ord_2` | 6 | 3 (unnamed) | DLL import | #21 (Imports and runtime) |
| `0x006ecd90` | `xinput1_3.dll!ord_3` | 6 | 1 (unnamed) | DLL import | #21 (Imports and runtime) |
| `0x006ed06e` | `msvcr90.dll!memset` | 6 | 80 (CreateCameraPath_impl) | DLL import | #21 (Imports and runtime) |
| `0x006ed080` | `_ftol2_sse` | 171 | 221 (ActivateLevitation_impl, ActivateSlideshowControlHandler_impl, AddCreditsTextToMesh_impl) | static CRT | #21 (Imports and runtime) |
| `0x006ed156` | `msvcr90.dll!memcpy` | 6 | 118 (EReadBufferedFile::Read, EWin32StreamingFile::Read, EWriteBufferedFile::Write) | DLL import | #21 (Imports and runtime) |
| `0x006ed1d6` | `_onexit` | 156 | 1 (atexit) | static CRT | #21 (Imports and runtime) |
| `0x006ed272` | `_onexit$finally` | 9 | 1 (_onexit) | static CRT | #21 (Imports and runtime) |
| `0x006ed27b` | `atexit` | 23 | 23 (dynamic initializer for g_lineNormals, dynamic initializer for g_linePoints) | static CRT | #21 (Imports and runtime) |
| `0x006ed292` | `msvcr90.dll!_CIsqrt` | 6 | 27 (FindTrajectory_impl, SetMeshLookAtParams_impl, math_sqrt) | DLL import | #21 (Imports and runtime) |
| `0x006ed2b0` | `msvcr90.dll!_CIcos` | 6 | 70 (math_cos) | DLL import | #21 (Imports and runtime) |
| `0x006ed2b6` | `msvcr90.dll!_CIexp` | 6 | 7 (math_exp) | DLL import | #21 (Imports and runtime) |
| `0x006ed2bc` | `msvcr90.dll!_CIfmod` | 6 | 10 (math_mod) | DLL import | #21 (Imports and runtime) |
| `0x006ed2c2` | `msvcr90.dll!_CIacos` | 6 | 5 (math_acos) | DLL import | #21 (Imports and runtime) |
| `0x006ed2c8` | `msvcr90.dll!_CIatan2` | 6 | 4 (AlignY_impl, math_atan2) | DLL import | #21 (Imports and runtime) |
| `0x006ed2d4` | `msvcr90.dll!_CIsin` | 6 | 69 (math_sin) | DLL import | #21 (Imports and runtime) |
| `0x006ed2e0` | `msvcr90.dll!_CIasin` | 6 | 4 (math_asin) | DLL import | #21 (Imports and runtime) |
| `0x006ed2f0` | `_allmul` | 52 | 2 (unnamed) | static CRT | #21 (Imports and runtime) |
| `0x006ed330` | `_chkstk` | 43 | 8 (unnamed) | static CRT | #21 (Imports and runtime) |
| `0x006ed386` | `msvcr90.dll!floor` | 6 | 3 (math_floor) | DLL import | #21 (Imports and runtime) |
| `0x006ed392` | `msvcr90.dll!_CItan` | 6 | 6 (math_tan) | DLL import | #21 (Imports and runtime) |
| `0x006ed398` | `msvcr90.dll!_CIlog10` | 6 | 4 (math_log10) | DLL import | #21 (Imports and runtime) |
| `0x006ed3b6` | `msvcr90.dll!_CIpow` | 6 | 7 (math_pow) | DLL import | #21 (Imports and runtime) |
| `0x006ed3d4` | `msvcr90.dll!_CIatan` | 6 | 3 (FindTrajectory_impl, math_atan) | DLL import | #21 (Imports and runtime) |
| `0x006ed41c` | `msvcr90.dll!_setjmp3` | 6 | 3 (luaD_runprotected) | DLL import | #21 (Imports and runtime) |
| `0x006ed480` | `__tmainCRTStartup` | 479 | 0 | static CRT | #21 (Imports and runtime) |
| `0x006ed79f` | `WinMainCRTStartup` | 10 | 0 | static CRT | #21 (Imports and runtime) |
| `0x006ed7c0` | `_allshr` | 33 | 1 (unnamed) | static CRT | #21 (Imports and runtime) |
| `0x006ed7f0` | `_alldiv` | 170 | 1 (unnamed) | static CRT | #21 (Imports and runtime) |
| `0x006ed8ca` | `msvcr90.dll!_CIlog` | 6 | 1 (math_log) | DLL import | #21 (Imports and runtime) |
| `0x006edb2c` | `msvcr90.dll!_unlock` | 6 | 1 (_onexit$finally) | DLL import | #21 (Imports and runtime) |
| `0x006edb32` | `msvcr90.dll!__dllonexit` | 6 | 1 (_onexit) | DLL import | #21 (Imports and runtime) |
| `0x006edb3e` | `msvcr90.dll!_lock` | 6 | 1 (_onexit) | DLL import | #21 (Imports and runtime) |
| `0x006edb4c` | `__SEH_prolog4` | 69 | 2 (__tmainCRTStartup, _onexit) | static CRT | #21 (Imports and runtime) |
| `0x006edb91` | `__SEH_epilog4` | 20 | 2 (__tmainCRTStartup, _onexit) | static CRT | #21 (Imports and runtime) |
| `0x006edc1a` | `msvcr90.dll!_amsg_exit` | 6 | 1 (__tmainCRTStartup) | DLL import | #21 (Imports and runtime) |
| `0x006edc90` | `_ValidateImageBase` | 53 | 1 (_IsNonwritableInCurrentImage) | static CRT | #21 (Imports and runtime) |
| `0x006edcd0` | `_FindPESection` | 68 | 1 (_IsNonwritableInCurrentImage) | static CRT | #21 (Imports and runtime) |
| `0x006edd20` | `_IsNonwritableInCurrentImage` | 189 | 1 (__tmainCRTStartup) | static CRT | #21 (Imports and runtime) |
| `0x006eddde` | `msvcr90.dll!_initterm` | 6 | 1 (__tmainCRTStartup) | DLL import | #21 (Imports and runtime) |
| `0x006edde4` | `msvcr90.dll!_initterm_e` | 6 | 1 (__tmainCRTStartup) | DLL import | #21 (Imports and runtime) |
| `0x006ede5e` | `__security_init_cookie` | 150 | 1 (WinMainCRTStartup) | static CRT | #21 (Imports and runtime) |
