# Native Link Unresolved Symbols & Substitutes (#27)

> Generated from `engine/functions.csv`, `engine/triage.json`, and `src/game/*.cpp` by `contribute/tools/native_link_table.py`.
> Re-run `python -B contribute/tools/native_link_table.py --write` after matching or stubbing symbols; CI checks this file for drift.

## Link Readiness Overview

| Path / Substitute | Entries | Mapped Bytes | Status |
| :--- | ---: | ---: | :--- |
| **Reconstructed (`matching`)** | 3,975 / 10,930 | 404,693 / 2,935,679 | Runs reconstructed C/C++ (includes 0 Lua 4.0 runtime functions) |
| original code | 6,724 | 2,410,351 | Unresolved — requires substitute or native match |
| stub (LUA_FUNCTION_TODO) | 158 | 103,784 | Unresolved — requires substitute or native match |
| stub (LUA_FUNCTION_NOSTACK_TODO) | 12 | 14,886 | Unresolved — requires substitute or native match |
| static CRT | 16 | 1,695 | Unresolved — requires substitute or native match |
| DLL import | 45 | 270 | Unresolved — requires substitute or native match |

## Unresolved Breakdown by Owning Issue

| Owning Issue | Subsystem Queue | Unresolved Entries | Mapped Bytes |
| :--- | :--- | ---: | ---: |
| #22 | Unclassified | 6,441 | 2,115,463 |
| #20 | Boundary review | 7 | 135,921 |
| #11 | Entities | 128 | 60,161 |
| #23 | UI | 64 | 53,683 |
| #13 | Rendering | 101 | 53,143 |
| #7 | Animation | 23 | 38,963 |
| #8 | Scripts | 25 | 28,589 |
| #12 | Physics | 53 | 22,346 |
| #14 | Audio | 14 | 7,333 |
| #9 | Resources | 22 | 6,072 |
| #10 | Meshes | 13 | 4,591 |
| #21 | Imports and runtime | 61 | 1,965 |
| #6 | Dispatcher | 1 | 1,664 |
| #5 | Action helpers | 1 | 734 |
| #15 | Input and saves | 1 | 358 |

## Named Unresolved Symbols (237 entries)

Every named unmatched symbol currently referenced in `engine/functions.csv` or stubbed in `src/game/*.cpp`:

| Address | Symbol | Bytes | Caller / Source | Current Substitute | Owning Issue |
| :--- | :--- | ---: | :--- | :--- | :--- |
| `0x004130b0` | `Vector3::operator+=` | 67 | `pointer` | original code | #11 (Entities) |
| `0x004135c0` | `operator*(float, const Vector3 &)` | 74 | `pointer` | original code | #11 (Entities) |
| `0x004137f0` | `EMatrix::TransformVector` | 169 | `pointer` | original code | #11 (Entities) |
| `0x00418a10` | `Vector3::Cross` | 127 | `pointer` | original code | #11 (Entities) |
| `0x00434400` | `AddLineCollision_impl` | 364 | `linecollision_lua.cpp` | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x00434710` | `CreateTightropeCollision_impl` | 1,024 | `linecollision_lua.cpp` | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x00434b70` | `Spline_AddSkip_impl` | 316 | `linecollision_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x00434ef0` | `Spline_GetRight_impl` | 274 | `linecollision_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x00435070` | `Spline_FindClosestTo_impl` | 385 | `linecollision_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x00435260` | `Spline_FindClosest_impl` | 529 | `linecollision_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x0056bf50` | `PointVisibleFromCamera_impl` | 305 | `camera_lua.cpp` | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x0056c0f0` | `EntityVisibleFromCamera_impl` | 347 | `camera_lua.cpp` | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x0056d660` | `SetChaseCameraAzimuth_impl` | 300 | `camera_lua.cpp` | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x0056e710` | `CreateCameraPath_impl` | 1,961 | `camera_lua.cpp` | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x0056ef20` | `LoadCameraPath_impl` | 1,751 | `camera_lua.cpp` | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x0056f700` | `RunCameraPath` | 651 | `camera_lua.cpp` | stub (LUA_FUNCTION_NOSTACK_TODO) | #13 (Rendering) |
| `0x00570510` | `DrawLine_impl` | 365 | `debugmenu_lua.cpp` | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x005706e0` | `DrawSphere_impl` | 295 | `debugmenu_lua.cpp` | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x00570870` | `DrawText_impl` | 265 | `debugmenu_lua.cpp` | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005709e0` | `DrawCircle_impl` | 790 | `debugmenu_lua.cpp` | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x00570d60` | `DrawCylinder_impl` | 859 | `debugmenu_lua.cpp` | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x00571120` | `DebugDumpCollisionMem_impl` | 221 | `debugmenu_lua.cpp` | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x00571bf0` | `DebugResetRaz_impl` | 277 | `debugmenu_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x00571f70` | `DumpSkeletonInfo_impl` | 208 | `debugmenu_lua.cpp` | stub (LUA_FUNCTION_TODO) | #7 (Animation) |
| `0x00572220` | `DebugHookVars_impl` | 5,724 | `debugmenu_lua.cpp` | stub (LUA_FUNCTION_TODO) | #22 (Unclassified) |
| `0x005739b0` | `TestBitfields_impl` | 536 | `debugmenu_lua.cpp` | stub (LUA_FUNCTION_TODO) | #22 (Unclassified) |
| `0x00573d40` | `SetTriCache_impl` | 247 | `debugmenu_lua.cpp` | stub (LUA_FUNCTION_TODO) | #22 (Unclassified) |
| `0x00574280` | `DebugDumpMemory_impl` | 114 | `debugmenu_lua.cpp` | stub (LUA_FUNCTION_TODO) | #22 (Unclassified) |
| `0x00575410` | `FragDebug_CanSee_impl` | 306 | `debugmenu_lua.cpp` | stub (LUA_FUNCTION_TODO) | #22 (Unclassified) |
| `0x00575720` | `SetPCDisplayOptions_impl` | 456 | `debugmenu_lua.cpp` | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x005762a0` | `SetupWaterTextures_impl` | 465 | `water_lua.cpp` | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x0057b1c0` | `LPEDrawWaveyCircle_impl` | 529 | `particles_lua.cpp` | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x0057b440` | `LPEDrawWaveyEllipse_impl` | 563 | `particles_lua.cpp` | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x0057b6e0` | `LPEDrawWaveyHelix_impl` | 803 | `particles_lua.cpp` | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x0057c050` | `LPEDrawWaveySkeleton_impl` | 544 | `particles_lua.cpp` | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x0057c2d0` | `LPEDrawWaveyCurve_impl` | 738 | `particles_lua.cpp` | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x0057ca40` | `PESetDistribution_impl` | 4,277 | `particles_lua.cpp` | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x0057ec10` | `PESetGlare_impl` | 343 | `particles_lua.cpp` | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x00582b70` | `FindPathToEntity_impl` | 1,610 | `navigation_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x00583950` | `FindPathToPosition_impl` | 1,794 | `navigation_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005840c0` | `IsPositionOnPath_impl` | 331 | `navigation_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x00584520` | `IsEntityOnPath_impl` | 361 | `navigation_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005846f0` | `IsPathToEntitySolid_impl` | 1,042 | `navigation_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x00584b70` | `IsPathToPositionSolid_impl` | 1,087 | `navigation_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x00585010` | `GetPathInfo_impl` | 1,113 | `navigation_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005854d0` | `SlerpVectors_impl` | 443 | `navigation_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005856f0` | `RegisterNavLink_impl` | 1,065 | `navigation_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x00585b80` | `ConnectNavLinks_impl` | 392 | `navigation_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x00585d70` | `DisconnectNavLink_impl` | 346 | `navigation_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005861e0` | `RegisterNavObstacle_impl` | 898 | `navigation_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005865d0` | `DeregisterNavObstacle_impl` | 462 | `navigation_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x00586800` | `ListNavObstacles_impl` | 267 | `navigation_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x00586970` | `RenderReachable_impl` | 286 | `navigation_lua.cpp` | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x00586c70` | `CheckForCollision_impl` | 822 | `collision_lua.cpp` | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x00587010` | `MultiCheckCollision_impl` | 1,118 | `collision_lua.cpp` | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x005874d0` | `SetSwitchableCollisionEnable_impl` | 270 | `collision_lua.cpp` | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x00587640` | `SnapEntityToGround_impl` | 694 | `collision_lua.cpp` | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x00587960` | `GetEntityGround_impl` | 151 | `collision_lua.cpp` | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x00588310` | `SetEntityCollideCylinder_impl` | 306 | `collision_lua.cpp` | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x005884b0` | `SetEntityCollideSphere_impl` | 854 | `collision_lua.cpp` | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x00588e70` | `SetPhysicsState_impl` | 278 | `collision_lua.cpp` | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x00588ff0` | `GetPhysicsState_impl` | 257 | `collision_lua.cpp` | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x00589880` | `CubeGravityForAll_impl` | 376 | `collision_lua.cpp` | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x00589a60` | `GetPhysicsConstant_impl` | 162 | `collision_lua.cpp` | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x00589b70` | `SetMass_impl` | 159 | `collision_lua.cpp` | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x00589ed0` | `Rail_ShowClosestPoints_impl` | 352 | `collision_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x0058a090` | `PrecomputeTrajectory_impl` | 1,079 | `collision_lua.cpp` | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x0058d680` | `CreateTKClaw_impl` | 533 | `powers_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x0058ff20` | `SetVolumeFogColor_impl` | 426 | `render_lua.cpp` | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x00590810` | `SetShadowColor_impl` | 400 | `render_lua.cpp` | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x00591020` | `SetLightRigBoost_impl` | 365 | `render_lua.cpp` | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x00591590` | `SetGlareColor_impl` | 411 | `render_lua.cpp` | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x005918e0` | `SetMotionBlurInput_impl` | 382 | `render_lua.cpp` | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x00592320` | `RenderSpline_impl` | 640 | `render_lua.cpp` | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x005927d0` | `RenderLightTrail_impl` | 1,054 | `render_lua.cpp` | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x005931b0` | `PlayVideo_impl` | 550 | `render_lua.cpp` | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x00593bf0` | `SetEntityColor_impl` | 422 | `render_lua.cpp` | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x005943d0` | `SetEntityAura_impl` | 392 | `render_lua.cpp` | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x00594790` | `SetEntitySolidColor_impl` | 409 | `render_lua.cpp` | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x00595500` | `SetLightColor_impl` | 537 | `render_lua.cpp` | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x005980d0` | `PlaySoundWithBabble` | 2,099 | `sound_lua.cpp` | stub (LUA_FUNCTION_NOSTACK_TODO) | #14 (Audio) |
| `0x0059f110` | `SplineSetValues_impl` | 438 | `splinepath_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005a0030` | `Trigger_GetListeners_impl` | 185 | `trigger_lua.cpp` | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x005a0e40` | `TriggerOBB_SetExtent_impl` | 482 | `trigger_lua.cpp` | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x005a1090` | `TriggerMesh_New_impl` | 714 | `trigger_lua.cpp` | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x005a1500` | `GetTriggerVolumeBounds_impl` | 312 | `trigger_lua.cpp` | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x005a1860` | `RegisterTriggerVolume_impl` | 326 | `trigger_lua.cpp` | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x005a1a10` | `UnregisterTriggerVolume_impl` | 280 | `trigger_lua.cpp` | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x005a1c40` | `SayLine` | 3,070 | `dialog_lua.cpp` | stub (LUA_FUNCTION_NOSTACK_TODO) | #14 (Audio) |
| `0x005a2cc0` | `SetMeshSayLineParams_impl` | 522 | `dialog_lua.cpp` | stub (LUA_FUNCTION_TODO) | #14 (Audio) |
| `0x005a3130` | `SetPrintMessageParams_impl` | 536 | `dialog_lua.cpp` | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005a34d0` | `PrintMessage` | 1,465 | `dialog_lua.cpp` | stub (LUA_FUNCTION_NOSTACK_TODO) | #23 (UI) |
| `0x005a4230` | `DisplayText3_impl` | 1,176 | `dialog_lua.cpp` | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005a4730` | `AdjustColor3_impl` | 257 | `dialog_lua.cpp` | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x005a4c90` | `DrawStringWorldSpace_impl` | 402 | `dialog_lua.cpp` | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x005a4e90` | `DisplayText_impl` | 2,346 | `dialog_lua.cpp` | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005a5ae0` | `AdjustTextLine_impl` | 1,575 | `dialog_lua.cpp` | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005a6350` | `CollectiblePickedUp_impl` | 514 | `dialog_lua.cpp` | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005a6af0` | `UI_AddFigment_impl` | 373 | `dialog_lua.cpp` | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005a6dc0` | `RecordControllerInput_impl` | 358 | `dialog_lua.cpp` | stub (LUA_FUNCTION_TODO) | #15 (Input and saves) |
| `0x005a77c0` | `Add2DLine_impl` | 466 | `dialog_lua.cpp` | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005a7ac0` | `Draw2DLine_impl` | 385 | `dialog_lua.cpp` | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005a7cb0` | `AddSprite_impl` | 415 | `dialog_lua.cpp` | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005a7eb0` | `AddSpriteHandle_impl` | 1,124 | `dialog_lua.cpp` | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005a8380` | `SpriteAdjust_impl` | 1,511 | `dialog_lua.cpp` | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005a8e20` | `RegisterCollectible_impl` | 484 | `dialog_lua.cpp` | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005a9070` | `DialogChoiceAddOatmealTextures_impl` | 402 | `dialog_lua.cpp` | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005a9210` | `DialogChoiceBubble` | 1,069 | `dialog_lua.cpp` | stub (LUA_FUNCTION_NOSTACK_TODO) | #23 (UI) |
| `0x005a96a0` | `DialogChoiceSetLineColor_impl` | 327 | `dialog_lua.cpp` | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005a9a70` | `SetDialogBubbleFontColors_impl` | 457 | `dialog_lua.cpp` | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005a9dd0` | `JournalAddGoal_impl` | 388 | `dialog_lua.cpp` | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005aa3d0` | `JournalAddMovie_impl` | 451 | `dialog_lua.cpp` | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005ab660` | `SetQuickMenuTextColor_impl` | 248 | `dialog_lua.cpp` | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005ab8b0` | `AddTutorialBox_impl` | 408 | `dialog_lua.cpp` | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005abc20` | `AddMapLabel_impl` | 572 | `dialog_lua.cpp` | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005abec0` | `CollectibleToJournalDisplay_impl` | 322 | `dialog_lua.cpp` | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005adf50` | `AddCreditsTextToMesh_impl` | 586 | `dialog_lua.cpp` | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005ae200` | `SetCreditsText_impl` | 561 | `dialog_lua.cpp` | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005ae630` | `GetStringDims_impl` | 731 | `dialog_lua.cpp` | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005aee20` | `AddFontTexturedMesh_impl` | 528 | `dialog_lua.cpp` | stub (LUA_FUNCTION_TODO) | #23 (UI) |
| `0x005b0ce0` | `AttachInventoryEntityToPlayer_impl` | 692 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005b13b0` | `AttachKnapsackToPlayer_impl` | 370 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005b1690` | `GetBoneWorldPosition_impl` | 585 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #7 (Animation) |
| `0x005b1a80` | `RotateTowards2D` | 1,147 | `script_lua.cpp` | stub (LUA_FUNCTION_NOSTACK_TODO) | #11 (Entities) |
| `0x005b1f00` | `RotateTowards3D` | 1,256 | `script_lua.cpp` | stub (LUA_FUNCTION_NOSTACK_TODO) | #11 (Entities) |
| `0x005b2450` | `GetEntityOrientationVector_impl` | 307 | `gap` | original code | #11 (Entities) |
| `0x005b2bb0` | `RotateEntityY_impl` | 1,029 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005b3400` | `VectorToEuler_impl` | 689 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005b3c10` | `GetAngleBetween_impl` | 430 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005b3e20` | `GetAxisAngleBetween_impl` | 484 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005b4070` | `RotateLike_impl` | 476 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005b42b0` | `MathRotateY_impl` | 382 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005b4490` | `ApplyOrientation_impl` | 576 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005b4730` | `InvertOrientation_impl` | 364 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005b50b0` | `ShootEntityAtTarget_impl` | 920 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005b54b0` | `LaunchEntity_impl` | 636 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005b5790` | `FindTrajectory_impl` | 1,841 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x005b6fa0` | `SetMeshLookAtParams_impl` | 331 | `gap` | original code | #10 (Meshes) |
| `0x005b73b0` | `GetHeadForwardVector_impl` | 435 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005b7eb0` | `SpawnScript_impl` | 2,207 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #8 (Scripts) |
| `0x005b8930` | `SendMessageEx_impl` | 679 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #8 (Scripts) |
| `0x005b8f20` | `FindScriptObject_impl` | 429 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #8 (Scripts) |
| `0x005b9d10` | `FindNearestEntity_impl` | 1,181 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005ba7d0` | `ForEachEntityInRadius` | 1,228 | `script_lua.cpp` | stub (LUA_FUNCTION_NOSTACK_TODO) | #11 (Entities) |
| `0x005baca0` | `foreach_entity` | 1,427 | `script_lua.cpp` | stub (LUA_FUNCTION_NOSTACK_TODO) | #11 (Entities) |
| `0x005bb2f0` | `foreach_lso` | 451 | `script_lua.cpp` | stub (LUA_FUNCTION_NOSTACK_TODO) | #11 (Entities) |
| `0x005bb4c0` | `foreach_entity_unsafe` | 585 | `script_lua.cpp` | stub (LUA_FUNCTION_NOSTACK_TODO) | #11 (Entities) |
| `0x005bc710` | `XSayLine_impl` | 386 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #14 (Audio) |
| `0x005bca70` | `SetSkeletonScale_impl` | 423 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #7 (Animation) |
| `0x005bf2a0` | `FadeToColor_impl` | 889 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x005bf680` | `MakeDialogFile_impl` | 961 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #9 (Resources) |
| `0x005bfbb0` | `LoadBlendAnim_impl` | 581 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #7 (Animation) |
| `0x005c17c0` | `GetOrientation_impl` | 509 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005c2a40` | `LoadMesh_impl` | 437 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #10 (Meshes) |
| `0x005c2c60` | `LoadWorldMesh_impl` | 657 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #10 (Meshes) |
| `0x005c2f60` | `SetWorldMeshActive_impl` | 543 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #10 (Meshes) |
| `0x005c31e0` | `DebugDumpDomainEntities_impl` | 480 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005c3520` | `LoadAnim_impl` | 521 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #7 (Animation) |
| `0x005c3a20` | `LoadPriorityAnim_impl` | 455 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #7 (Animation) |
| `0x005c3f20` | `IsPlayingAnim_impl` | 541 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #7 (Animation) |
| `0x005c41a0` | `GetAnimCompletion_impl` | 633 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #7 (Animation) |
| `0x005c4480` | `SetAnimCompletion_impl` | 551 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #7 (Animation) |
| `0x005c4710` | `GetCurrentAnimName_impl` | 351 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #7 (Animation) |
| `0x005c4c70` | `CreateObject_impl` | 463 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005c4fa0` | `GetDirectoryListing_impl` | 330 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #9 (Resources) |
| `0x005c50f0` | `DoFileDirectory` | 438 | `script_lua.cpp` | stub (LUA_FUNCTION_NOSTACK_TODO) | #9 (Resources) |
| `0x005c5850` | `AttachDecal_impl` | 1,697 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #13 (Rendering) |
| `0x005c6aa0` | `EvaluateCurve_impl` | 753 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #8 (Scripts) |
| `0x005c6e70` | `NudgeTowardPosition_impl` | 1,255 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005c7ec0` | `NativeMulQuatVec_impl` | 319 | `script_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005ca370` | `RotateBraintank_impl` | 437 | `braintank_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005ed9d0` | `MoverAddSpring_impl` | 788 | `mover_lua.cpp` | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x005edeb0` | `MoverAddTorqueSpring_impl` | 1,030 | `mover_lua.cpp` | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x005ee6d0` | `MoverAddWaterSpring_impl` | 423 | `mover_lua.cpp` | stub (LUA_FUNCTION_TODO) | #12 (Physics) |
| `0x005ee8e0` | `RelativeRazPos_impl` | 144 | `mover_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x005f2920` | `PlayerGetSuckStatus_LLLL_impl` | 283 | `ladder_lua.cpp` | stub (LUA_FUNCTION_TODO) | #11 (Entities) |
| `0x006eb98e` | `dinput8.dll!DirectInput8Create` | 6 | `pointer` | DLL import | #21 (Imports and runtime) |
| `0x006eccd0` | `d3d9.dll!Direct3DCreate9` | 6 | `gap` | DLL import | #21 (Imports and runtime) |
| `0x006eccd6` | `d3dx9_40.dll!D3DXSaveSurfaceToFileA` | 6 | `pointer` | DLL import | #21 (Imports and runtime) |
| `0x006eccdc` | `d3dx9_40.dll!D3DXAssembleShader` | 6 | `pointer` | DLL import | #21 (Imports and runtime) |
| `0x006ecce2` | `d3dx9_40.dll!D3DXCreateBuffer` | 6 | `pointer` | DLL import | #21 (Imports and runtime) |
| `0x006ecce8` | `d3dx9_40.dll!D3DXCompileShader` | 6 | `pointer` | DLL import | #21 (Imports and runtime) |
| `0x006eccee` | `d3dx9_40.dll!D3DXGetShaderConstantTable` | 6 | `pointer` | DLL import | #21 (Imports and runtime) |
| `0x006eccf4` | `d3dx9_40.dll!D3DXFilterTexture` | 6 | `gap` | DLL import | #21 (Imports and runtime) |
| `0x006eccfa` | `d3dx9_40.dll!D3DXMatrixLookAtRH` | 6 | `pointer` | DLL import | #21 (Imports and runtime) |
| `0x006ecd00` | `d3dx9_40.dll!D3DXMatrixPerspectiveFovRH` | 6 | `pointer` | DLL import | #21 (Imports and runtime) |
| `0x006ecd06` | `d3dx9_40.dll!D3DXMatrixOrthoRH` | 6 | `pointer` | DLL import | #21 (Imports and runtime) |
| `0x006ecd0c` | `d3dx9_40.dll!D3DXMatrixReflect` | 6 | `pointer` | DLL import | #21 (Imports and runtime) |
| `0x006ecd12` | `d3dx9_40.dll!D3DXMatrixRotationQuaternion` | 6 | `pointer` | DLL import | #21 (Imports and runtime) |
| `0x006ecd18` | `d3dx9_40.dll!D3DXMatrixInverse` | 6 | `pointer` | DLL import | #21 (Imports and runtime) |
| `0x006ecd1e` | `d3dx9_40.dll!D3DXVec4Transform` | 6 | `pointer` | DLL import | #21 (Imports and runtime) |
| `0x006ecd24` | `d3dx9_40.dll!D3DXQuaternionMultiply` | 6 | `pointer` | DLL import | #21 (Imports and runtime) |
| `0x006ecd2a` | `d3dx9_40.dll!D3DXQuaternionRotationMatrix` | 6 | `pointer` | DLL import | #21 (Imports and runtime) |
| `0x006ecd36` | `dsound.dll!ord_1` | 6 | `pointer` | DLL import | #21 (Imports and runtime) |
| `0x006ecd7e` | `isactwin.dll!ord_2` | 6 | `pointer` | DLL import | #21 (Imports and runtime) |
| `0x006ecd84` | `audiodrv.dll!ord_3` | 6 | `pointer` | DLL import | #21 (Imports and runtime) |
| `0x006ecd8a` | `xinput1_3.dll!ord_2` | 6 | `pointer` | DLL import | #21 (Imports and runtime) |
| `0x006ecd90` | `xinput1_3.dll!ord_3` | 6 | `pointer` | DLL import | #21 (Imports and runtime) |
| `0x006ed06e` | `msvcr90.dll!memset` | 6 | `code` | DLL import | #21 (Imports and runtime) |
| `0x006ed080` | `_ftol2_sse` | 171 | `gap` | static CRT | #21 (Imports and runtime) |
| `0x006ed156` | `msvcr90.dll!memcpy` | 6 | `code` | DLL import | #21 (Imports and runtime) |
| `0x006ed1d6` | `_onexit` | 156 | `pointer` | static CRT | #21 (Imports and runtime) |
| `0x006ed272` | `_onexit$finally` | 9 | `pointer` | static CRT | #21 (Imports and runtime) |
| `0x006ed27b` | `atexit` | 23 | `pointer` | static CRT | #21 (Imports and runtime) |
| `0x006ed292` | `msvcr90.dll!_CIsqrt` | 6 | `pointer` | DLL import | #21 (Imports and runtime) |
| `0x006ed2b0` | `msvcr90.dll!_CIcos` | 6 | `gap` | DLL import | #21 (Imports and runtime) |
| `0x006ed2b6` | `msvcr90.dll!_CIexp` | 6 | `pointer` | DLL import | #21 (Imports and runtime) |
| `0x006ed2bc` | `msvcr90.dll!_CIfmod` | 6 | `gap` | DLL import | #21 (Imports and runtime) |
| `0x006ed2c2` | `msvcr90.dll!_CIacos` | 6 | `gap` | DLL import | #21 (Imports and runtime) |
| `0x006ed2c8` | `msvcr90.dll!_CIatan2` | 6 | `pointer` | DLL import | #21 (Imports and runtime) |
| `0x006ed2d4` | `msvcr90.dll!_CIsin` | 6 | `gap` | DLL import | #21 (Imports and runtime) |
| `0x006ed2e0` | `msvcr90.dll!_CIasin` | 6 | `pointer` | DLL import | #21 (Imports and runtime) |
| `0x006ed2f0` | `_allmul` | 52 | `code` | static CRT | #21 (Imports and runtime) |
| `0x006ed330` | `_chkstk` | 43 | `code` | static CRT | #21 (Imports and runtime) |
| `0x006ed386` | `msvcr90.dll!floor` | 6 | `gap` | DLL import | #21 (Imports and runtime) |
| `0x006ed392` | `msvcr90.dll!_CItan` | 6 | `pointer` | DLL import | #21 (Imports and runtime) |
| `0x006ed398` | `msvcr90.dll!_CIlog10` | 6 | `pointer` | DLL import | #21 (Imports and runtime) |
| `0x006ed3b6` | `msvcr90.dll!_CIpow` | 6 | `gap` | DLL import | #21 (Imports and runtime) |
| `0x006ed3d4` | `msvcr90.dll!_CIatan` | 6 | `pointer` | DLL import | #21 (Imports and runtime) |
| `0x006ed41c` | `msvcr90.dll!_setjmp3` | 6 | `pointer` | DLL import | #21 (Imports and runtime) |
| `0x006ed480` | `__tmainCRTStartup` | 479 | `code` | static CRT | #21 (Imports and runtime) |
| `0x006ed79f` | `WinMainCRTStartup` | 10 | `code` | static CRT | #21 (Imports and runtime) |
| `0x006ed7c0` | `_allshr` | 33 | `gap` | static CRT | #21 (Imports and runtime) |
| `0x006ed7f0` | `_alldiv` | 170 | `gap` | static CRT | #21 (Imports and runtime) |
| `0x006ed8ca` | `msvcr90.dll!_CIlog` | 6 | `pointer` | DLL import | #21 (Imports and runtime) |
| `0x006edb2c` | `msvcr90.dll!_unlock` | 6 | `pointer` | DLL import | #21 (Imports and runtime) |
| `0x006edb32` | `msvcr90.dll!__dllonexit` | 6 | `pointer` | DLL import | #21 (Imports and runtime) |
| `0x006edb3e` | `msvcr90.dll!_lock` | 6 | `pointer` | DLL import | #21 (Imports and runtime) |
| `0x006edb4c` | `__SEH_prolog4` | 69 | `code` | static CRT | #21 (Imports and runtime) |
| `0x006edb91` | `__SEH_epilog4` | 20 | `code` | static CRT | #21 (Imports and runtime) |
| `0x006edc1a` | `msvcr90.dll!_amsg_exit` | 6 | `code` | DLL import | #21 (Imports and runtime) |
| `0x006edc90` | `_ValidateImageBase` | 53 | `code` | static CRT | #21 (Imports and runtime) |
| `0x006edcd0` | `_FindPESection` | 68 | `code` | static CRT | #21 (Imports and runtime) |
| `0x006edd20` | `_IsNonwritableInCurrentImage` | 189 | `code` | static CRT | #21 (Imports and runtime) |
| `0x006eddde` | `msvcr90.dll!_initterm` | 6 | `code` | DLL import | #21 (Imports and runtime) |
| `0x006edde4` | `msvcr90.dll!_initterm_e` | 6 | `code` | DLL import | #21 (Imports and runtime) |
| `0x006ede5e` | `__security_init_cookie` | 150 | `code` | static CRT | #21 (Imports and runtime) |
