// The textures of the game, found by name.
#include <math.h>
#include <string.h>
#include "engine.h"
#include "classes.h"
#include "diagnostic.h"
#include "estring.h"
#include "resource_cache.h"

// The names here are provisional.
class EPackedFile {
public:
    ~EPackedFile();                 // 0x006ab780
    POOL_ELEMENT_DELETE
};

class EIdleTimer {
public:
    double GetTime();               // 0x006a75a0, always 0
};

extern EIdleTimer g_loadTimer;      // 0x00786b80

bool SplitPath(const char *path, char *folder, char *file);     // 0x006a6fa0
void TrackDartTexture(const char *name, EResource *resource);   // 0x004802e0

void CopyLower(char *out, const char *text);                    // 0x006a6ed0, provisional name
void ReplaceLetter(char *text, char from, char to);             // 0x006a6d20, provisional name

template <> inline void TArray<ETextureName>::Clear();
template <> inline void TArray<ETextureName>::Clear() // 0x00484b30
{
    if (ArrayClearUsesElementLoop<ETextureName>::value) {
        for (unsigned int i = 0; i < m_count; i++)
            ((ETextureName *)m_data)[i].~ETextureName();
    }
    Reserve(sizeof(ETextureName), 0);
}

// The same object as EResourceManager, with the cache as its base. Provisional name.
class ETextureManager : public ResourceCache {
public:
    ETextureManager();
    ~ETextureManager();
    void ReleaseAll(bool keepLocked);

    EDataArray<EResource> *m_resources; // 0x20
    char *m_trapTextureString;          // 0x24
    TArray<ETextureName> m_names;       // 0x28
    TArray<EItem_485280> m_34;          // 0x34
    TArray<EItem_485280> m_40;          // 0x40
};

inline int ByteCount(int size, int count) { return size * count; }

enum {
    TEXTURE_LOCKED = 1,
    TEXTURE_PROCEDURAL = 4,
    TEXTURE_KEEP = 8
};

// Adds a texture without any data yet.
unsigned int EResourceManager::AddEmptyTexture(const char *name, unsigned int flags) // 0x00480460
{
    char cacheName[0x104];
    GetCacheName(cacheName, name);
    unsigned int cached = (unsigned int)((ResourceCache *)this)->Lookup(cacheName, 0);
    if (cached)
        return cached;
    unsigned int id = m_resources->ElementNew();
    void *replaced = ((ResourceCache *)this)->Insert(cacheName, (void *)id);
    EResource *res = m_resources->ElementGet(id);
    res->m_name = StrDup(cacheName, 0x17);
    res->m_data = (void **)new (0x17) EMemStorage[sizeof(void *)];
    res->m_data[0] = 0;
    res->m_8 = 0;
    res->m_flags = flags;
    return id;
}

void EResourceManager::SetTexture(unsigned int id, void *texture) // 0x00480550
{
    EResource *resource = m_resources->ElementGet(id);
    resource->m_data[0] = texture;
}

int EResourceManager::AddTexture(void *tex, bool keep, const char *name) // 0x00480580
{
    unsigned int id = m_resources->ElementNew();
    EResource *resource = m_resources->ElementGet(id);
    resource->m_data = (void **)new (0x17) EMemStorage[sizeof(void *)];
    if (name)
        resource->m_name = StrDup(name, 0x17);
    else
        resource->m_name = StrDup("Procedural", 0x17);
    resource->m_data[0] = tex;
    resource->m_flags = TEXTURE_PROCEDURAL + (keep ? TEXTURE_KEEP : 0);
    return resource->m_dataId;
}

void EResourceManager::ReleaseTexture(int id, bool destroy) // 0x00481920
{
    EResource *resource = m_resources->ElementTryToGet(id);
    if (!resource)
        return;
    for (int i = 0; i < resource->GetFrameCount(); i++) {
        g_game->m_renderer->ReleaseTexture((unsigned int)resource->m_data[i], true);
        if (resource->m_8)
            g_game->m_renderer->FreePalette(((unsigned int *)resource->m_8)[i]);
    }
    if (destroy)
        ((ResourceCache *)this)->Remove(resource->GetName(), 0);
    m_resources->ElementDelete(resource);
}

void *EResourceManager::GetPalette(unsigned int id) // 0x00481c20
{
    if (!id)
        return 0;
    EResource *resource = m_resources->ElementGet(id);
    if (!resource)
        return 0;
    if (!resource->m_8)
        return 0;
    return *(void **)resource->m_8;
}

// Returns the frame for the real time, and leaves the animation as it is.
void *EResourceManager::GetRealTimeTexture(void *handle) // 0x00481cf0
{
    EResource *resource = Get(handle);
    if (!resource)
        return 0;
    if (resource->m_anim) {
        EAnimTexture anim = *resource->m_anim;
        AdvanceAnimation(&anim, true);
        return GetTexture(handle, &anim);
    }
    return resource->m_data[0];
}

// Loads a texture, or returns the one that is already loaded. A file can be given when it is
// already in memory; it is deleted afterwards.
// Not matched yet: the first two temporary strings are destroyed with inline code in the original.
void *EResourceManager::Load(const char *name, unsigned int flags, EPackedFile *file) // 0x0047fcc0
{
    char cacheName[0x104];
    GetCacheName(cacheName, name);
    unsigned int cached = (unsigned int)((ResourceCache *)this)->Lookup(cacheName, 0);
    if (cached) {
        if (flags & TEXTURE_LOCKED) {
            EResource *locked = m_resources->ElementGet(cached);
            if (!(locked->m_flags & TEXTURE_LOCKED) && g_game->m_startupComplete)
                g_game->m_scripts.Break(EString(0, "Texture '%s' being changed to Locked after startup is complete. Operation not allowed", name).GetText(), 0);
            else
                locked->m_flags |= TEXTURE_LOCKED;
            TrackDartTexture(cacheName, locked);
        }
        if (file)
            ReleaseTexture(cached, true);
        else
            return (void *)cached;
    }
    if ((flags & TEXTURE_LOCKED) && g_game->m_startupComplete) {
        g_game->m_scripts.Break(EString(0, "Texture '%s' added as common after startup is complete. Operation not allowed", name).GetText(), 0);
        flags &= ~TEXTURE_LOCKED;
    }
    if (g_game->m_productionLoading && g_game->GetGameState() == 3 && !g_game->m_e5) {
        g_game->m_scripts.Break(EString(0, "Texture preload error: '%s' <%s>", cacheName, g_game->GetLoadingLevel()).GetText(), 0);
        return g_game->m_defaultTexture;
    }
    MakeRoom(0x100000);
    unsigned int id = m_resources->ElementNew();
    void *replaced = ((ResourceCache *)this)->Insert(cacheName, (void *)id);
    EResource *res = m_resources->ElementGet(id);
    res->m_flags = flags;
    if (file) {
        bool hasFile = file != 0;
        bool noFile = file == 0;
        res->m_data = (void **)new (0x17) EMemStorage[sizeof(void *)];
        res->m_data[0] = LoadFromFile(file, res->m_flags, hasFile, noFile);
        delete file;
        file = 0;
        if (!res->m_data[0]) {
            m_resources->ElementDelete(res);
            ((ResourceCache *)this)->Remove(cacheName, 0);
            return g_game->m_defaultTexture;
        }
        res->m_name = StrDup(cacheName, 0x17);
    } else if (!LoadFiles(cacheName, res)) {
        m_resources->ElementDelete(res);
        ((ResourceCache *)this)->Remove(cacheName, 0);
        return g_game->m_defaultTexture;
    }
    if (g_game->m_compressNormalMaps && strstr(cacheName, "_norm.")) {
        int format = g_game->m_renderer->GetTextureFormat(res->m_data[0]);
        if (!format) {
            void *compressed = 0;
            int width, height;
            compressed = CompressNormalMap(res->m_data[0], &width, &height);
            if (compressed) {
                g_game->m_renderer->ReleaseTexture((unsigned int)res->m_data[0], true);
                res->m_data[0] = compressed;
                g_loadTimer.GetTime();
                char path[0x104];
                if (SplitPath(cacheName, 0, path)) {
                    char *extension = strrchr(path, '.');
                    if (extension) {
                        strncpy(extension + 1, "dds", 4);
                        g_game->m_renderer->SaveTexture(compressed, g_game->m_defaultPalette, g_diagnosticFileFactory->ResolvePath(path, 4, 0, 0));
                    }
                }
            }
        } else if (format != 14)
            res->GetFormatSize();
    }
    TrackDartTexture(cacheName, res);
    return res->m_handle;
}

// Sets the frame for the current time.
void EResourceManager::AdvanceAnimation(EAnimTexture *anim, bool realTime) // 0x00481d60
{
    float now = realTime ? g_game->GetRealTimeMs() : g_game->GetTimeMs();
    float delta = now - anim->m_startTime;
    if (delta < 0.0)
        delta = 0.0f;
    if (anim->m_framerate == 0.0)
        return;
    switch (anim->m_playMode) {
    case EAnimTexture::LOOP: {
        float numFrames = anim->m_frameCount;
        float total = numFrames * 1000.0 / anim->m_framerate;
        float time = fmodf(delta, total);
        float newFrame = floorf(numFrames * time / total);
        anim->m_frame = newFrame;
        anim->m_forward = true;
        break;
    }
    case EAnimTexture::ONCE:
        if (anim->m_frame < anim->m_frameCount - 1) {
            float numFrames = anim->m_frameCount;
            float total = numFrames * 1000.0 / anim->m_framerate;
            float time = total - 1.0 > delta ? delta : total - 1.0;
            float newFrame = floorf(numFrames * time / total);
            anim->m_forward = true;
            anim->m_frame = newFrame;
        } else
            anim->m_playMode = EAnimTexture::STOPPED;
        break;
    case EAnimTexture::INTRO_LOOP: {
        float numFrames = anim->m_frameCount;
        float total = numFrames * 1000.0 / anim->m_framerate;
        float begin = anim->m_loopFrame * 1000.0 / anim->m_framerate;
        float time;
        if (delta > begin)
            time = begin + fmodf(delta - begin, total - begin);
        else
            time = delta;
        float newFrame = floorf(numFrames * time / total);
        anim->m_frame = newFrame;
        anim->m_forward = true;
        break;
    }
    case EAnimTexture::PING_PONG: {
        float numFrames = anim->m_frameCount * 2 - 2;
        float total = numFrames * 1000.0 / anim->m_framerate;
        float time = fmodf(delta, total);
        float newFrame = floorf(numFrames * time / total);
        if (newFrame < anim->m_frameCount) {
            anim->m_frame = newFrame;
            anim->m_forward = true;
        } else {
            anim->m_frame = numFrames - newFrame;
            anim->m_forward = false;
        }
        break;
    }
    case EAnimTexture::PING_PONG_TO_START:
        if (anim->m_frame != 1.0 || anim->m_forward == true) {
            float numFrames = anim->m_frameCount * 2 - 2;
            float total = numFrames * 1000.0 / anim->m_framerate;
            float time = fmodf(delta, total);
            float newFrame = floorf(numFrames * time / total);
            if (newFrame < anim->m_frameCount) {
                anim->m_frame = newFrame;
                anim->m_forward = true;
            } else {
                anim->m_frame = numFrames - newFrame;
                anim->m_forward = false;
            }
        }
        break;
    case EAnimTexture::PING_PONG_TO_END:
        if (anim->m_frame != anim->m_frameCount - 1 || !anim->m_forward) {
            float numFrames = anim->m_frameCount * 2 - 2;
            float total = numFrames * 1000.0 / anim->m_framerate;
            float time = total - 1.0 > delta ? delta : total - 1.0;
            float newFrame = floorf(numFrames * time / total);
            if (newFrame < anim->m_frameCount) {
                anim->m_frame = newFrame;
                anim->m_forward = true;
            } else {
                anim->m_frame = numFrames - newFrame;
                anim->m_forward = false;
            }
        } else
            anim->m_playMode = EAnimTexture::STOPPED;
        break;
    case EAnimTexture::PING_PONG_ONCE:
        if (anim->m_frame != 1.0 || anim->m_forward == true) {
            float numFrames = anim->m_frameCount * 2 - 2;
            float total = numFrames * 1000.0 / anim->m_framerate;
            float time = total - 1.0 > delta ? delta : total - 1.0;
            float newFrame = floorf(numFrames * time / total);
            if (newFrame < anim->m_frameCount) {
                anim->m_frame = newFrame;
                anim->m_forward = true;
            } else {
                anim->m_frame = numFrames - newFrame;
                anim->m_forward = false;
            }
        } else
            anim->m_playMode = EAnimTexture::STOPPED;
        break;
    }
    if (anim->m_frame >= anim->m_frameCount)
        anim->m_frame = anim->m_frame - 1.0;
}

void EResourceManager::UpdateAnimations() // 0x00481c70
{
    int i;
    EResource *resource;
    for (i = 0, resource = &m_resources->m_data[i]; i <= m_resources->m_lastIndex; i++, resource++) {
        if (!m_resources->ElementIsUsed(resource))
            continue;
        if (resource->m_anim)
            AdvanceAnimation(resource->m_anim, false);
    }
}

// Counts the memory of the textures of Dart, once for each.
void TrackDartTexture(const char *name, EResource *resource) // 0x004802e0
{
    if (!g_game->m_journalEnabled && strstr(name, "characters\\dart\\")) {
        for (TArrayIterator<unsigned int> iterator(g_game->m_dartTextures); iterator.IsValid(); iterator.Next()) {
            if (iterator.Get() == resource->m_dataId)
                return;
        }
        int last = g_game->m_dartTextureSize;
        for (int j = 0; j < resource->GetFrameCount(); j++)
            g_game->m_dartTextureSize += g_game->m_renderer->GetTextureSize(resource->m_data[j], 0);
        if (last < 0x200000)
            g_game->m_dartTextures.Add(resource->m_dataId);
    }
}

// Makes the name that a texture has in the list: small letters, backslashes, no folder of the
// tools, and "_norm.dds" for a height map.
void EResourceManager::GetCacheName(char *out, const char *name) // 0x00484220
{
    char lowName[0x108];
    CopyLower(lowName, name);
    char *s = strstr(lowName, "workresource");
    if (s)
        s += ByteCount(sizeof(char), sizeof("workresource"));
    else {
        s = strstr(lowName, "testresource");
        if (s)
            s += ByteCount(sizeof(char), sizeof("testresource"));
        else
            s = lowName;
    }
    if (*s == '\\' || *s == '/')
        s++;
    strncpy(out, s, 0x104);     // no end mark after 0x104 letters or more (OB-025)
    ReplaceLetter(out, '/', '\\');
    int len = strlen(out);
    if (len > 4 && out[len - 4] == '.')
        strncpy(&out[len - 4], ".dds", 4);
    if (len > 7 && len < 0x102) {
        if (strcmp(&out[len - 7], "_hf.dds") == 0)
            strncpy(&out[len - 7], "_norm.dds", 9);
    }
}

// Deletes the textures, but can keep the locked ones. Textures from code are only deleted when
// they have the flag for it.
// Not matched yet: the original reserves 8 more bytes of stack space.
void ETextureManager::ReleaseAll(bool keepLocked) // 0x00481a00
{
    int i;
    EResource *resource;
    for (i = 0, resource = &m_resources->m_data[i]; i <= m_resources->m_lastIndex; i++, resource++) {
        if (!m_resources->ElementIsUsed(resource))
            continue;
        if (!(keepLocked && resource->IsLocked()) && (!resource->IsProcedural() || resource->CanRelease()))
            ((EResourceManager *)this)->ReleaseTexture(resource->m_dataId, true);
    }
    TArrayIterator<ETextureName> it(m_names);
    while (it.IsValid()) {
        if (keepLocked && it.Get().m_locked)
            it.Next();
        else
            it.Remove();
    }
    m_34.SetCount(0, false);
    m_40.SetCount(0, false);
}

ETextureManager::ETextureManager() // 0x0047fb30
    : ResourceCache(0x17), m_trapTextureString(0), m_names(0, false), m_34(0, false), m_40(0, false)
{
    m_resources = new EDataArray<EResource>("Game Textures", 0x400, 0, 0x17);
}

// Not matched yet: only the stack space is different.
ETextureManager::~ETextureManager() // 0x0047fbd0
{
    ReleaseAll(false);
    delete m_resources;
    m_resources = 0;
    delete[] (EMemStorage *)m_trapTextureString;
    m_trapTextureString = 0;
}
