// The sections the profiler measured. The measurement is empty in this build, but every section
// still registers its name, so these are original names. The addresses follow the order of the
// original source files.
#include "profile_scope.h"

EProfileSection::EProfileSection(const char *name, int group, bool expanded) // 0x006a7570
{
}

EProfileSection g_sectionCMUpdate("cm_update", 3, false);             // 0x0078300c, 0x006ee3e0
EProfileSection g_sectionCMCollide("cm_collide", 3, false);           // 0x0078300d, 0x006ee400
EProfileSection g_sectionCMTune("cm_tune", 3, false);                 // 0x0078300e, 0x006ee420
EProfileSection g_sectionCMUniq("cm_uniq", 3, false);                 // 0x0078300f, 0x006ee440
EProfileSection g_sectionDebugRender("DebugRender", 5, false);        // 0x007831b4, 0x006ee850
EProfileSection g_sectionDecalPreprocess("DecalPreprocess", 2, false);// 0x007831b9, 0x006ee8b0
EProfileSection g_sectionDecalRender("DecalRender", 5, false);        // 0x007831ba, 0x006ee8d0
EProfileSection g_sectionSceneTraversal("SceneTraversal", 5, false);  // 0x007831e0, 0x006ee950
EProfileSection g_sectionColSphTri("col_sph/tri", 3, false);          // 0x007832c8, 0x006eed80
EProfileSection g_sectionColSphSph("Col_sph/sph", 3, false);          // 0x00783466, 0x006eee60
EProfileSection g_sectionMeshFragPreprocess("MeshFragPreprocess", 5, false);// 0x007836e0, 0x006eef30
EProfileSection g_sectionMeshFragRender("MeshFragRender", 5, false);  // 0x007836e1, 0x006eef50
EProfileSection g_sectionBlendVerts("BlendVerts", 5, false);          // 0x007836e2, 0x006eef70
EProfileSection g_sectionNavigation("Navigation", 2, false);          // 0x00783a38, 0x006ef020
EProfileSection g_sectionPhysAll("Phys All", 3, true);                // 0x00786ac8, 0x006ef1b0
EProfileSection g_sectionPhysColl("Phys Coll", 3, false);             // 0x00786ac9, 0x006ef1d0
EProfileSection g_sectionSpritePreprocess("SpritePreprocess", 5, false);// 0x00786b78, 0x006ef350
EProfileSection g_sectionSpriteRender("SpriteRender", 5, false);      // 0x00786b79, 0x006ef370
EProfileSection g_sectionPalettizeBumpmap("PalettizeBumpmap", 2, false);// 0x00786b80, 0x006ef3d0
EProfileSection g_sectionWaterPreprocess("WaterPreprocess", 2, false);// 0x00786c14, 0x006ef500
EProfileSection g_sectionWaterRender("WaterRender", 5, false);        // 0x00786c15, 0x006ef520
EProfileSection g_sectionPose("Pose", 2, false);                      // 0x00786c48, 0x006ef5a0
EProfileSection g_sectionParticleUpdate("ParticleUpdate", 2, false);  // 0x007878a4, 0x006ef7a0
EProfileSection g_sectionParticlePreprocess("ParticlePreprocess", 2, false);// 0x007878a5, 0x006ef7c0
EProfileSection g_sectionParticleRender("ParticleRender", 5, false);  // 0x007878a6, 0x006ef7e0
EProfileSection g_sectionInitFrame("InitFrame", 0, true);             // 0x0078bc5c, 0x006f0260
EProfileSection g_sectionLuaScripts("LuaScripts", 0, true);           // 0x0078bc5d, 0x006f0280
EProfileSection g_sectionCamera("Camera", 4, true);                   // 0x0078bc5e, 0x006f02a0
EProfileSection g_sectionSimulateFrame("SimulateFrame", 0, true);     // 0x0078bc5f, 0x006f02c0
EProfileSection g_sectionRunAffectors("RunAffectors", 0, true);       // 0x0078bc60, 0x006f02e0
EProfileSection g_sectionRun1Affector("Run1Affector", 0, true);       // 0x0078bc61, 0x006f0300
EProfileSection g_sectionProcessEntities("ProcessEntities", 0, true); // 0x0078bc62, 0x006f0320
EProfileSection g_sectionProcess1Entity("Process1Entity", 0, true);   // 0x0078bc63, 0x006f0340
EProfileSection g_sectionPostProcessEntities("PostProcessEntities", 0, true);// 0x0078bc64, 0x006f0360
EProfileSection g_sectionSoundUpdate("SoundUpdate", 2, false);        // 0x0078bc65, 0x006f0380
EProfileSection g_sectionRenderFrame("RenderFrame", 5, true);         // 0x0078bc66, 0x006f03a0
EProfileSection g_sectionPresentFrame("PresentFrame", 5, true);       // 0x0078bc67, 0x006f03c0
EProfileSection g_sectionMiscUpdates("MiscUpdates", 0, false);        // 0x0078bc68, 0x006f03e0
EProfileSection g_sectionRenderSceneGeometry("RenderSceneGeometry", 2, false);// 0x0078be80, 0x006f0560
EProfileSection g_sectionRenderSceneOverlays("RenderSceneOverlays", 2, false);// 0x0078be81, 0x006f0580
