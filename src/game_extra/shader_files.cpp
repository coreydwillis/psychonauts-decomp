// Reads the shader files and gives them to the renderer. The names of the functions are provisional.
#include <stdio.h>
#include <string.h>
#include "engine.h"
#include "classes.h"
#include "diagnostic.h"
#include "device_caps.h"

enum { MAX_SHADER_PATH = 0x104, MAX_SHADER_TEXT = 0x4000, READ_SHADER_FILES = true };

// Kinds of data for each vertex, up to -1.
static const int MESH_FORMATS[] = { 3, 9, -1 };             // 0x0070c1dc
static const int SPRITE_FORMATS[] = { 5, -1 };              // 0x0070c1e8
static const int BASE_TEXTURE_FORMATS[] = { 5, -1 };        // 0x0070c1f0
static const int POINT_SPRITE_FORMATS[] = { 2, -1 };        // 0x0070c1f8
static const int PARTICLE_FORMATS[] = { 7, -1 };            // 0x0070c200
static const int WATER_FORMATS[] = { 1, -1 };               // 0x0070c208

// Text that is put around the text of a file.
static const char VERTEX_SHADER_START[] = "";               // 0x0070c210
static const char VERTEX_SHADER_END[] = "";                 // 0x0070c211
static const char PIXEL_SHADER_END[] = "";                  // 0x0070c212
static const char PIXEL_SHADER_START[] = "ps.1.1\n";        // 0x0070c214
extern int g_vertexShaderStartLength;                       // 0x0078c7a4
extern int g_vertexShaderEndLength;                         // 0x0078c7a8
extern int g_pixelShaderStartLength;                        // 0x0078c7ac
extern int g_pixelShaderEndLength;                          // 0x0078c7b0

// The caller frees the text.
char *GameApp::LoadShaderSource(const char *name, unsigned int *size, __int64 *time, bool isPixelShader) // 0x00519d70
{
    char fullName[MAX_SHADER_PATH];
    if (isPixelShader) {
        if (strstr(name, "fpo"))
            sprintf_safe(fullName, sizeof(fullName), "Workresource\\PixelShaders\\fpo\\%s", name);
        else if (strstr(name, "hlps"))
            sprintf_safe(fullName, sizeof(fullName), "Workresource\\PixelShaders\\hlps\\%s", name);
        else
            sprintf_safe(fullName, sizeof(fullName), "Workresource\\PixelShaders\\Preprocessed_win32\\%s", name);
    } else {
        _snprintf(fullName, sizeof(fullName) - 1, "Workresource\\VertexShaders\\%s", name);
        fullName[sizeof(fullName) - 1] = 0;
    }
    DiagnosticFile *handle = g_diagnosticFileFactory->Open(fullName, 0x400, 0);
    if (!handle)
        return 0;
    *size = handle->GetFilesize();
    *time = handle->GetFiletime();
    char *data = (char *)new (0) EMemStorage[*size];
    handle->Read(data, 1, *size);
    handle->Close();
    return data;
}

unsigned int GameApp::LoadVertexShader(const char *name, const int *vertexFormats) // 0x00519f20
{
    unsigned int shader;
    if (READ_SHADER_FILES) {
        __int64 fileTime;
        unsigned int newSize;
        char *file = LoadShaderSource(name, &newSize, &fileTime, false);
        if (!file)
            return 0;
        int total = 0;
        char source[MAX_SHADER_TEXT];
        if (strstr(name, "vpo")) {
            memcpy(source, file, newSize);
            source[newSize] = 0;
            total = newSize;
        } else {
            memcpy(source + total, VERTEX_SHADER_START, g_vertexShaderStartLength);
            total += g_vertexShaderStartLength;
            memcpy(source + total, file, newSize);
            total += newSize;
            memcpy(source + total, VERTEX_SHADER_END, g_vertexShaderEndLength);
            total += g_vertexShaderEndLength;
            source[total] = 0;
            total = newSize;
        }
        delete[] (EMemStorage *)file;
        file = 0;
        shader = m_renderer->AssembleVertexShader(source, total, name, vertexFormats, fileTime);
    } else {
        shader = m_renderer->AssembleVertexShader("", 0, name, vertexFormats, 0);
    }
    return shader;
}

unsigned int GameApp::LoadPixelShader(const char *name) // 0x0051a0c0
{
    unsigned int shader;
    if (READ_SHADER_FILES) {
        __int64 fileTime;
        unsigned int newSize;
        char *file = LoadShaderSource(name, &newSize, &fileTime, true);
        if (!file)
            return 0;
        int total = 0;
        char source[MAX_SHADER_TEXT];
        if (strstr(name, "hlps") || strstr(name, "fpo")) {
            memcpy(source, file, newSize);
            source[newSize] = 0;
            total = newSize;
        } else {
            memcpy(source + total, PIXEL_SHADER_START, g_pixelShaderStartLength);
            total += g_pixelShaderStartLength;
            memcpy(source + total, file, newSize);
            total += newSize;
            memcpy(source + total, PIXEL_SHADER_END, g_pixelShaderEndLength);
            total += g_pixelShaderEndLength;
        }
        delete[] (EMemStorage *)file;
        file = 0;
        shader = m_renderer->CompilePixelShader(source, total, name, fileTime);
    } else {
        shader = m_renderer->CompilePixelShader("", 0, name, 0);
    }
    return shader;
}

bool GameApp::InitVertexShaders() // 0x0051a260
{
    m_xRayVertexShader = LoadVertexShader("XRay.vsh", MESH_FORMATS);
    m_diffuseColorVertexShader = LoadVertexShader("DiffuseColor.vsh", WATER_FORMATS);
    m_spriteVertexShader = LoadVertexShader("Sprite.vsh", SPRITE_FORMATS);
    m_pointSpriteVertexShader = LoadVertexShader("PointSprite.vsh", POINT_SPRITE_FORMATS);
    m_particleVertexShader = LoadVertexShader("ParticleBB.vsh", PARTICLE_FORMATS);
    m_particleNonUniformVertexShader = LoadVertexShader("ParticleBBNonUniform.vsh", PARTICLE_FORMATS);
    m_cheapWaterVertexShader = LoadVertexShader("CheapWater.vsh", WATER_FORMATS);
    m_waterVertexShader = LoadVertexShader("Water.vsh", WATER_FORMATS);
    m_zSpriteVertexShader = LoadVertexShader("ZSprite.vsh", PARTICLE_FORMATS);
    m_baseTextureVertexShader = LoadVertexShader("BaseTexture.vsh", BASE_TEXTURE_FORMATS);
    InitRunTimeVertexShaders();
    return true;
}

bool GameApp::InitPixelShaders() // 0x0051a390
{
    bool hasPixelShaders = m_renderer->m_caps.m_pixelShadersSupported;
    if (hasPixelShaders) {
        m_diffuseColorShader = LoadPixelShader("DiffuseColor.fpo");
        m_diffuseColorAlphaShader = LoadPixelShader("DiffuseColorAlpha.fpo");
        m_meshPixelShaders[0][0][0] = LoadPixelShader("Color1Tex.fpo");
        m_meshPixelShaders[0][0][1] = LoadPixelShader("Color1TexBright.fpo");
        m_meshPixelShaders[0][1][0] = LoadPixelShader("Color1TexDetail.fpo");
        m_meshPixelShaders[0][1][1] = LoadPixelShader("Color1TexDetailBright.fpo");
        m_meshPixelShaders[1][0][0] = LoadPixelShader("Color1TexLM.fpo");
        m_meshPixelShaders[1][0][1] = LoadPixelShader("Color1TexLMBright.fpo");
        m_meshPixelShaders[1][1][0] = LoadPixelShader("Color1TexLMDetail.fpo");
        m_meshPixelShaders[1][1][1] = LoadPixelShader("Color1TexLMDetailBright.fpo");
        m_meshPixelShaders[2][0][0] = LoadPixelShader("Color2Tex.fpo");
        m_meshPixelShaders[2][0][1] = LoadPixelShader("Color2TexBright.fpo");
        m_meshPixelShaders[2][1][0] = LoadPixelShader("Color2TexDetail.fpo");
        m_meshPixelShaders[2][1][1] = LoadPixelShader("Color2TexDetailBright.fpo");
        m_meshPixelShaders[3][0][0] = LoadPixelShader("Color2TexLM.fpo");
        m_meshPixelShaders[3][0][1] = LoadPixelShader("Color2TexLMBright.fpo");
        m_meshPixelShaders[3][1][0] = LoadPixelShader("Color2TexLMDetail.fpo");
        m_meshPixelShaders[3][1][1] = LoadPixelShader("Color2TexLMDetailBright.fpo");
        m_color2MaskShader = LoadPixelShader("Color2TexMask.fpo");
        m_color3Shaders[0][0] = LoadPixelShader("Color3Tex.fpo");
        m_color3Shaders[0][1] = LoadPixelShader("Color3TexBright.fpo");
        m_color3Shaders[1][0] = LoadPixelShader("Color3TexDetail.fpo");
        m_color3Shaders[1][1] = LoadPixelShader("Color3TexDetailBright.fpo");
        m_color3LightmapShaders[0] = LoadPixelShader("Color3TexLM.fpo");
        m_color3LightmapShaders[1] = LoadPixelShader("Color3TexLMBright.fpo");
        m_luminanceTextureShader = LoadPixelShader("LuminanceTexture.fpo");
        m_alphaCombineBlitShader = LoadPixelShader("AlphaCombineBlit.fpo");
        m_alphaInverseCombineBlitShader = LoadPixelShader("AlphaInverseCombineBlit.fpo");
        m_subtractBlitShader = LoadPixelShader("SubtractBlit.fpo");
        m_constantAlphaBlitShader = LoadPixelShader("ConstantAlphaBlit.fpo");
        m_destAlphaShader = LoadPixelShader("DestAlpha.fpo");
        m_reflectCubeShaders[0] = LoadPixelShader("ReflectCube.fpo");
        m_reflectCubeShaders[1] = LoadPixelShader("ReflectCubeBright.fpo");
        m_diffuseLightBumpShader = LoadPixelShader("DiffuseLightBump.fpo");
        m_attenLightShader = LoadPixelShader("AttenLight.fpo");
        m_attenLightBaseShader = LoadPixelShader("AttenLightBase.fpo");
        m_attenLightLightmapShader = LoadPixelShader("AttenLightLM.fpo");
        m_attenLightBumpShader = LoadPixelShader("AttenLightBump.fpo");
        m_filterBlitShader = LoadPixelShader("FilterBlit.fpo");
        m_distortionBlitShader = LoadPixelShader("DistortionBlit.fpo");
        m_specularLightShaders[0][0] = LoadPixelShader("SpecularLightPower2.fpo");
        m_specularLightShaders[0][1] = LoadPixelShader("SpecularLightPower4.fpo");
        m_specularLightShaders[0][2] = LoadPixelShader("SpecularLightPower8.fpo");
        m_specularLightShaders[0][3] = LoadPixelShader("SpecularLightPower16.fpo");
        m_specularLightShaders[0][4] = LoadPixelShader("SpecularLightPower32.fpo");
        m_specularLightShaders[1][0] = LoadPixelShader("SpecularLightPower2Bright.fpo");
        m_specularLightShaders[1][1] = LoadPixelShader("SpecularLightPower4Bright.fpo");
        m_specularLightShaders[1][2] = LoadPixelShader("SpecularLightPower8Bright.fpo");
        m_specularLightShaders[1][3] = LoadPixelShader("SpecularLightPower16Bright.fpo");
        m_specularLightShaders[1][4] = LoadPixelShader("SpecularLightPower32Bright.fpo");
        m_lightmapBumpShader = LoadPixelShader("LightmapBump.fpo");
        m_lightmapInterpShader = LoadPixelShader("LightmapInterp.fpo");
        m_projectBaseShader = LoadPixelShader("ProjectBase.fpo");
        m_waterShader = LoadPixelShader("Water.fpo");
        m_cheapWaterShader = LoadPixelShader("CheapWater.fpo");
        m_distortionAlphaShader = LoadPixelShader("DistortionAlpha.fpo");
        m_edgeEnhancementShader = LoadPixelShader("EdgeEnhancement.fpo");
        m_screenWipeSubShader = g_game->LoadPixelShader("ScreenWipeSub.fpo");
        m_screenWipeAddShader = g_game->LoadPixelShader("ScreenWipeAdd.fpo");
    }
    return true;
}

char *GameApp::LoadGeomShaderSource(int geometry, unsigned int *size, __int64 *time) // 0x0051cbd0
{
    const char *file;
    switch (geometry) {
    case GEOMETRY_PROJECT:
        file = "Modules\\Geometry\\GeomProject.vsh";
        break;
    case GEOMETRY_PROJECT_BASIS:
        file = "Modules\\Geometry\\GeomProjectBasis.vsh";
        break;
    case GEOMETRY_SKIN:
        file = "Modules\\Geometry\\GeomHWSkin.vsh";
        break;
    case GEOMETRY_SKIN_BASIS:
        file = "Modules\\Geometry\\GeomHWSkinBasis.vsh";
        break;
    case GEOMETRY_BLEND:
        file = "Modules\\Geometry\\GeomHWBlend.vsh";
        break;
    case GEOMETRY_TRANSFORM:
        file = "Modules\\Geometry\\GeomTransform.vsh";
        break;
    }
    return LoadShaderSource(file, size, time, false);
}

char *GameApp::LoadDiffuseShaderSource(int diffuse, unsigned int *size, __int64 *time) // 0x0051cc60
{
    const char *file;
    switch (diffuse) {
    case DIFFUSE_MATERIAL:
        file = "Modules\\Diffuse\\DiffuseMaterial.vsh";
        break;
    case DIFFUSE_VERTEX_COLOR:
        file = "Modules\\Diffuse\\DiffuseVertexColor.vsh";
        break;
    case DIFFUSE_LIGHT_POINT:
        file = "Modules\\Diffuse\\DiffuseLightPoint.vsh";
        break;
    case DIFFUSE_LIGHT_SPOT:
        file = "Modules\\Diffuse\\DiffuseLightSpot.vsh";
        break;
    case DIFFUSE_SPECULAR_LIGHT:
        file = "Modules\\Diffuse\\DiffuseSpecularLight.vsh";
        break;
    case DIFFUSE_SPECULAR_LIGHT_PIXEL:
        file = "Modules\\Diffuse\\DiffuseSpecularLightPixel.vsh";
        break;
    case DIFFUSE_SPECULAR_LIGHTMAP:
        file = "Modules\\Diffuse\\DiffuseSpecularLightmap.vsh";
        break;
    case DIFFUSE_SPECULAR_VERTEX_COLOR:
        file = "Modules\\Diffuse\\DiffuseSpecularVertexColor.vsh";
        break;
    case DIFFUSE_REFLECT_FRESNEL:
        file = "Modules\\Diffuse\\DiffuseReflectFresnel.vsh";
        break;
    case DIFFUSE_PROJECT:
        file = "Modules\\Diffuse\\DiffuseProject.vsh";
        break;
    case DIFFUSE_LAYERED_FOG:
        file = "Modules\\Diffuse\\DiffuseLayeredFog.vsh";
        break;
    case DIFFUSE_EDGE_ALPHA:
        file = "Modules\\Diffuse\\DiffuseEdgeAlpha.vsh";
        break;
    case DIFFUSE_EDGE_LUMINANCE:
        file = "Modules\\Diffuse\\DiffuseEdgeLuminance.vsh";
        break;
    case DIFFUSE_INV_EDGE_ALPHA:
        file = "Modules\\Diffuse\\DiffuseInvEdgeAlpha.vsh";
        break;
    case DIFFUSE_INV_EDGE_LUMINANCE:
        file = "Modules\\Diffuse\\DiffuseInvEdgeLuminance.vsh";
        break;
    case DIFFUSE_NORMAL:
        file = "Modules\\Diffuse\\DiffuseNormal.vsh";
        break;
    case DIFFUSE_BASIS:
        file = "Modules\\Diffuse\\DiffuseBasis.vsh";
        break;
    }
    return LoadShaderSource(file, size, time, false);
}

char *GameApp::LoadFogShaderSource(int fog, unsigned int *size, __int64 *time) // 0x0051cd80
{
    const char *file;
    switch (fog) {
    case FOG_NONE:
        file = "Modules\\Fog\\FogNone.vsh";
        break;
    case FOG_LAYERED:
        file = "Modules\\Fog\\FogLayered.vsh";
        break;
    }
    return LoadShaderSource(file, size, time, false);
}

char *GameApp::LoadTextureShaderSource(int texture, unsigned int *size, __int64 *time) // 0x0051cdd0
{
    const char *file;
    switch (texture) {
    case TEXTURE_NONE:
        file = "Modules\\Texture\\TexNone.vsh";
        break;
    case TEXTURE_COORD1:
        file = "Modules\\Texture\\TexCoord1.vsh";
        break;
    case TEXTURE_COORD2:
        file = "Modules\\Texture\\TexCoord2.vsh";
        break;
    case TEXTURE_COORD3:
        file = "Modules\\Texture\\TexCoord3.vsh";
        break;
    case TEXTURE_COORD4:
        file = "Modules\\Texture\\TexCoord4.vsh";
        break;
    case TEXTURE_DETAIL1:
        file = "Modules\\Texture\\TexDetail1.vsh";
        break;
    case TEXTURE_DETAIL2:
        file = "Modules\\Texture\\TexDetail2.vsh";
        break;
    case TEXTURE_DETAIL3:
        file = "Modules\\Texture\\TexDetail3.vsh";
        break;
    case TEXTURE_TRANSFORM1:
        file = "Modules\\Texture\\TexTransform1.vsh";
        break;
    case TEXTURE_TRANSFORM2:
        file = "Modules\\Texture\\TexTransform2.vsh";
        break;
    case TEXTURE_TRANSFORM4:
        file = "Modules\\Texture\\TexTransform4.vsh";
        break;
    case TEXTURE_ANIMATE1:
        file = "Modules\\Texture\\TexAnimate1.vsh";
        break;
    case TEXTURE_ANIMATE2:
        file = "Modules\\Texture\\TexAnimate2.vsh";
        break;
    case TEXTURE_ANIMATE_DETAIL1:
        file = "Modules\\Texture\\TexAnimateDetail1.vsh";
        break;
    case TEXTURE_DIFFUSE_LIGHT_POINT:
        file = "Modules\\Texture\\TexDiffuseLightPoint.vsh";
        break;
    case TEXTURE_DIFFUSE_LIGHT_SPOT:
        file = "Modules\\Texture\\TexDiffuseLightSpot.vsh";
        break;
    case TEXTURE_SPECULAR_LIGHT_PIXEL:
        file = "Modules\\Texture\\TexSpecularLightPixel.vsh";
        break;
    case TEXTURE_LIGHTMAP1:
        file = "Modules\\Texture\\TexLightmap1.vsh";
        break;
    case TEXTURE_LIGHTMAP2:
        file = "Modules\\Texture\\TexLightmap2.vsh";
        break;
    case TEXTURE_LIGHTMAP3:
        file = "Modules\\Texture\\TexLightmap3.vsh";
        break;
    case TEXTURE_LIGHTMAP_BUMP1:
        file = "Modules\\Texture\\TexLightmapBump1.vsh";
        break;
    case TEXTURE_LIGHTMAP_BUMP2:
        file = "Modules\\Texture\\TexLightmapBump2.vsh";
        break;
    case TEXTURE_LIGHTMAP_BUMP3:
        file = "Modules\\Texture\\TexLightmapBump3.vsh";
        break;
    case TEXTURE_LIGHTMAP_LAYER1:
        file = "Modules\\Texture\\TexLightmapLayer1.vsh";
        break;
    case TEXTURE_LIGHTMAP_LAYER2:
        file = "Modules\\Texture\\TexLightmapLayer2.vsh";
        break;
    case TEXTURE_LIGHTMAP_LAYER3:
        file = "Modules\\Texture\\TexLightmapLayer3.vsh";
        break;
    case TEXTURE_LIGHTMAP_INTERP1:
        file = "Modules\\Texture\\TexLightmapInterp1.vsh";
        break;
    case TEXTURE_LIGHTMAP_INTERP2:
        file = "Modules\\Texture\\TexLightmapInterp2.vsh";
        break;
    case TEXTURE_LIGHTMAP_INTERP3:
        file = "Modules\\Texture\\TexLightmapInterp3.vsh";
        break;
    case TEXTURE_REFLECT:
        file = "Modules\\Texture\\TexReflect.vsh";
        break;
    case TEXTURE_ATTEN_LIGHT:
        file = "Modules\\Texture\\TexAttenLight.vsh";
        break;
    case TEXTURE_ATTEN_LIGHT_BASE:
        file = "Modules\\Texture\\TexAttenLightBase.vsh";
        break;
    case TEXTURE_ATTEN_LIGHT_BUMP:
        file = "Modules\\Texture\\TexAttenLightBump.vsh";
        break;
    case TEXTURE_ATTEN_LIGHT_LIGHTMAP1:
        file = "Modules\\Texture\\TexAttenLightLightmap1.vsh";
        break;
    case TEXTURE_ATTEN_LIGHT_LIGHTMAP2:
        file = "Modules\\Texture\\TexAttenLightLightmap2.vsh";
        break;
    case TEXTURE_ATTEN_LIGHT_LIGHTMAP3:
        file = "Modules\\Texture\\TexAttenLightLightmap3.vsh";
        break;
    case TEXTURE_PROJECT:
        file = "Modules\\Texture\\TexProject.vsh";
        break;
    case TEXTURE_PROJECT_BASE:
        file = "Modules\\Texture\\TexProjectBase.vsh";
        break;
    case TEXTURE_DISTORTION:
        file = "Modules\\Texture\\TexDistortion.vsh";
        break;
    }
    return LoadShaderSource(file, size, time, false);
}
