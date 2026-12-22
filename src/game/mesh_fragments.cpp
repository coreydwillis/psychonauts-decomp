// The fragments of meshes. Names are provisional, except for the texts.
#include "engine.h"
#include "classes.h"
#include "mesh_fragments.h"
#include "profile_scope.h"

extern EProfileGroup g_profileMeshes;      // 0x007836d0

// Fragments with flag 8 go last. They are sorted from far to near, the others from near to far.
bool FragmentGoesAfter(EMeshFragment *a, EMeshFragment *b); // 0x00454000

EMeshFragmentList::EMeshFragmentList() // 0x00445ff0
{
    m_dummyBlend = 0;
    m_dummySkin = 0;
    m_pool = new EDataArray<EMeshFragment>("Mesh Fragments", MAX_FRAGMENTS, 0, 7);
    for (int i = 0; i < NUM_LISTS; i++) {
        m_counts[i] = 0;
        m_lastCounts[i] = 0;
    }
    g_game->m_renderer->Unused67fa50(3, 0x4000);
    CreateDummyVertices();
}

EMeshFragmentList::~EMeshFragmentList() // 0x004460c0
{
    delete m_pool;
    m_pool = (EDataArray<EMeshFragment> *)0xdeadbeef;
    if (m_dummyBlend) {
        g_game->m_renderer->ReleaseVertices(m_dummyBlend);
        m_dummyBlend = 0;
    }
    if (m_dummySkin) {
        g_game->m_renderer->ReleaseVertices(m_dummySkin);
        m_dummySkin = 0;
    }
}

// Frees the unused geometry, and gives the fragments the new addresses.
// OB-041: leaves out the last fragment.
void EMeshFragmentList::Shrink(bool toFit) // 0x00446180
{
    if (!g_game->m_productionLoading)
        return;
    ELightmaps *geometries = g_game->m_lightmaps;
    EFragmentGeometry *newOld = geometries->m_data;
    if (toFit)
        geometries->SetCapacity(0, true);
    else
        geometries->ResetCapacity(true);
    EFragmentGeometry *base = geometries->m_data;
    int curLast = geometries->m_lastIndex;
    EMeshFragment *fragments = m_pool->m_data;
    for (int k = 0; k < m_pool->m_lastIndex; k++) {
        if (m_pool->ElementIsUsed(&fragments[k])) {
            int index = fragments[k].m_geometry - newOld;
            fragments[k].m_geometry = &base[index];
        }
    }
}

EMeshFragment *EMeshFragmentList::New() // 0x00446270
{
    unsigned int newId = m_pool->ElementNew();
    EMeshFragment *fragment = m_pool->ElementGet(newId);
    return fragment;
}

void EMeshFragmentList::Delete(EMeshFragment *fragment) // 0x004462a0
{
    m_pool->ElementDelete(fragment);
}

void EMeshFragmentList::Add(EMeshFragment *fragment) // 0x004462c0
{
    int list = fragment->m_mesh->m_drawList;
    fragment->m_frame = g_game->m_frameCount;
    m_ids[list][m_counts[list]] = fragment->m_dataId;
    m_counts[list]++;
}

void EMeshFragmentList::Clear() // 0x00446330
{
    for (int i = 0; i < NUM_LISTS; i++) {
        m_lastCounts[i] = m_counts[i];
        m_counts[i] = 0;
    }
}

void EMeshFragmentList::Sort(float time) // 0x00446390
{
    for (int list = 0; list < NUM_LISTS; list++) {
        if (m_counts[list] == 0)
            continue;
        for (int i = 0; i < m_counts[list]; i++) {
            EMeshFragment *fragment = m_pool->ElementGet(m_ids[list][i]);
            fragment->UpdateSortDistance(time);
        }
        m_pool->SortIds(m_ids[list], m_counts[list], FragmentGoesAfter);
    }
}

void EMeshFragmentList::DrawDefault(int list) // 0x00446460
{
    EProfileScope scope("Draw Default Fragments", &g_profileMeshes);
    g_game->m_drawList = list;
    for (int i = 0; i < m_counts[list]; i++) {
        EMeshFragment *fragment = m_pool->ElementGet(m_ids[list][i]);
        fragment->DrawDefault();
    }
}

void EMeshFragmentList::DrawZ(int list) // 0x00446d60
{
    EProfileScope scope("Draw Z-buffer Fragments", &g_profileMeshes);
    g_game->m_drawList = list;
    for (int i = 0; i < m_counts[list]; i++) {
        EMeshFragment *fragment = m_pool->ElementGet(m_ids[list][i]);
        if (fragment->m_flags & 8)
            break;
        fragment->DrawZ();
    }
}

void EMeshFragmentList::DrawEntityDefault(EMeshEntity *entity) // 0x00446e00
{
    EProfileScope scope("Draw Entity Default", &g_profileMeshes);
    TArray<EMeshFragment *> &parts = entity->GetMesh()->m_parts;
    for (unsigned int i = 0; i < parts.GetCount(); i++) {
        EMeshFragment *part = parts[i];
        part->m_entity = entity;
        if (part->m_frame == g_game->m_frameCount)
            part->DrawDefault();
    }
}

void EMeshFragmentList::DrawEntityBasic(EMeshEntity *entity) // 0x00446ea0
{
    EProfileScope scope("Draw Entity Basic", &g_profileMeshes);
    TArray<EMeshFragment *> &parts = entity->GetMesh()->m_parts;
    for (unsigned int i = 0; i < parts.GetCount(); i++) {
        EMeshFragment *part = parts[i];
        part->m_entity = entity;
        if (part->m_frame == g_game->m_frameCount)
            part->DrawBasic(0, 0);
    }
}

void EMeshFragmentList::DrawEntityConstantColor(EMeshEntity *entity, const Color &color, int unknown, bool skipTransparent) // 0x00446f40
{
    EProfileScope scope("Draw Entity Constant Color", &g_profileMeshes);
    TArray<EMeshFragment *> &parts = entity->GetMesh()->m_parts;
    for (unsigned int i = 0; i < parts.GetCount(); i++) {
        EMeshFragment *part = parts[i];
        if (skipTransparent && part->IsTransparent())
            continue;
        if (part->m_frame == g_game->m_frameCount) {
            part->m_entity = entity;
            part->DrawConstantColor(color, unknown);
        }
    }
}

void EMeshFragmentList::DrawEntityZ(EMeshEntity *entity) // 0x00447000
{
    EProfileScope scope("Draw Entity Z Only", &g_profileMeshes);
    TArray<EMeshFragment *> &parts = entity->GetMesh()->m_parts;
    for (unsigned int i = 0; i < parts.GetCount(); i++) {
        EMeshFragment *part = parts[i];
        if (part->m_frame == g_game->m_frameCount) {
            part->m_entity = entity;
            part->DrawZ();
        }
    }
}

void EMeshFragmentList::DrawEntityStencil(EMeshEntity *entity, int unknown, bool skipTransparent) // 0x004470a0
{
    EProfileScope scope("Draw Entity Stencil Only", &g_profileMeshes);
    TArray<EMeshFragment *> &parts = entity->GetMesh()->m_parts;
    for (unsigned int i = 0; i < parts.GetCount(); i++) {
        EMeshFragment *part = parts[i];
        if (skipTransparent && part->IsTransparent())
            continue;
        if (part->m_frame == g_game->m_frameCount) {
            part->m_entity = entity;
            part->DrawStencil(unknown);
        }
    }
}

void EMeshFragmentList::DrawEntityDistortion(EMeshEntity *entity, int a, int b, bool c) // 0x00447160
{
    EProfileScope scope("Draw Entity Distortion", &g_profileMeshes);
    TArray<EMeshFragment *> &parts = entity->GetMesh()->m_parts;
    for (unsigned int i = 0; i < parts.GetCount(); i++) {
        EMeshFragment *part = parts[i];
        if (part->m_frame == g_game->m_frameCount) {
            part->m_entity = entity;
            part->DrawDistortion(a, b, c);
        }
    }
}

void EMeshFragmentList::DrawEntityCoyote(EMeshEntity *entity) // 0x00447210
{
    EProfileScope scope("Draw Entity Coyote", &g_profileMeshes);
    TArray<EMeshFragment *> &parts = entity->GetMesh()->m_parts;
    for (unsigned int i = 0; i < parts.GetCount(); i++) {
        EMeshFragment *part = parts[i];
        if (part->m_frame == g_game->m_frameCount) {
            if (!part->HasFlag200()) {
                part->m_entity = entity;
                part->DrawCoyote();
            }
        }
    }
}

EMeshFragment *EMeshFragmentList::Get(int list, int index) // 0x004472c0
{
    unsigned int id = m_ids[list][index];
    return m_pool->ElementGet(id);
}

// How many were drawn in the frame before, in one list or for -1 in all.
int EMeshFragmentList::GetCount(int list) // 0x00447300
{
    if (list == -1) {
        int total = 0;
        for (int i = 0; i < NUM_LISTS; i++)
            total += m_lastCounts[i];
        return total;
    }
    return m_lastCounts[list];
}

void EMeshFragmentList::ClearEntityFlags() // 0x00447360
{
    for (int list = 0; list < NUM_LISTS; list++) {
        for (int i = 0; i < m_counts[list]; i++) {
            EMeshFragment *fragment = m_pool->ElementGet(m_ids[list][i]);
            if (fragment->m_entity)
                fragment->m_entity->SetSimFlag(8, false);
        }
    }
}

// For shaders that need blend weights or a skin, but get a mesh without them.
void EMeshFragmentList::CreateDummyVertices() // 0x00447420
{
    if (m_dummyBlend) {
        g_game->m_renderer->ReleaseVertices(m_dummyBlend);
        m_dummyBlend = 0;
    }
    if (m_dummySkin) {
        g_game->m_renderer->ReleaseVertices(m_dummySkin);
        m_dummySkin = 0;
    }
    m_dummyBlend = g_game->m_renderer->CreateVertices(0xf, NUM_DUMMY_VERTICES, 0, "Dummy Blend");
    void *blend = g_game->m_renderer->LockVertices(m_dummyBlend, NUM_DUMMY_VERTICES, 0, 0);
    memset(blend, 0, NUM_DUMMY_VERTICES * 0x18);
    g_game->m_renderer->UnlockVertices(m_dummyBlend);
    m_dummySkin = g_game->m_renderer->CreateVertices(0xd, NUM_DUMMY_VERTICES, 0, "Dummy HWSkin");
    ESkinWeight *skinData = (ESkinWeight *)g_game->m_renderer->LockVertices(m_dummySkin, NUM_DUMMY_VERTICES, 0, 0);
    for (int pI = 0; pI < NUM_DUMMY_VERTICES; pI++) {
        skinData[pI].m_bone = 0;
        skinData[pI].m_weight = 1.0f;
    }
    g_game->m_renderer->UnlockVertices(m_dummySkin);
}

EMeshFragment::EMeshFragment() // 0x004475b0
    : m_geometry(0), m_mesh(0), m_entity(0), m_frame(-1), m_vertices(0), m_skinVertices(0), m_color(g_white),
      m_sortDistance(0.0f), m_3c(1.0f), m_40(0), m_44(0), m_48(0), m_skin(0), m_anim(0), m_texture(0), m_flags(0)
{
}

// Original bug OB-042: does not test whether there is a geometry. There is none if Load failed.
EMeshFragment::~EMeshFragment() // 0x004476e0
{
    if (!m_shared)
        g_game->m_lightmaps->DeleteGeometry(m_geometry);
    delete m_skin;
    delete m_anim;
    if (m_vertices) {
        g_game->m_renderer->ReleaseVertices(m_vertices);
        m_vertices = 0;
    }
    if (m_skinVertices) {
        g_game->m_renderer->ReleaseVertices(m_skinVertices);
        m_skinVertices = 0;
    }
    delete m_40;
    delete m_44;
    delete m_48;
    m_skin = (EFragmentSkin *)0xdeadbeef;
    m_40 = (ECollisionMesh *)0xdeadbeef;
    m_44 = (ECollisionMesh *)0xdeadbeef;
    m_48 = (ECollisionMesh *)0xdeadbeef;
}

EMeshFragment *EMeshFragment::SetGeometry(EFragmentGeometry *geometry) // 0x00447840
{
    m_geometry = geometry;
    m_color = geometry->m_color;
    if ((geometry->m_kind & 1) && (geometry->m_morph->m_flags & 2)) {
        m_vertices = g_game->m_renderer->CreateVertices(3, geometry->m_numVertices, 2, "Dynamic Geometry Stream");
        void *vertices = g_game->m_renderer->LockVertices(m_vertices, geometry->m_numVertices, 0, 0);
        if (m_geometry->m_morph)
            memcpy(vertices, m_geometry->m_morph->m_vertices, m_geometry->m_numVertices * 0x18);
        g_game->m_renderer->UnlockVertices(m_vertices);
    }
    if (geometry->m_kind & 8) {
        m_skin = new EFragmentSkin;
        m_skin->m_data = geometry->m_skin;
        PrepareSkin();
        if (g_game->m_renderer->m_caps.m_softwareVertexShaders) {
            if (!m_vertices)
                m_vertices = g_game->m_renderer->CreateVertices(3, geometry->m_numVertices, 2, "Dynamic Geometry Stream");
            m_skinVertices = g_game->m_renderer->CreateVertices(0xe, geometry->m_numVertices, 2, "Dynamic Geometry Stream");
        }
    }
    m_flags = geometry->m_kind;
    return this;
}

bool EMeshFragment::Load(EStream *in, int version, int c, int d) // 0x00447a90
{
    EFragmentGeometry *geometry = g_game->m_lightmaps->NewGeometry();
    if (!geometry)
        return false;
    geometry->m_model = m_mesh->m_model;
    if (!geometry->Load(in, version, c, d))
        return false;
    SetGeometry(geometry);
    return true;
}

// Does nothing if another texture than the given old one is used.
// OB-039: without a texture, the channel gets the wrong size.
void EMeshFragment::SetBaseTexture(void *texture, void *old, bool keepFlags) // 0x00447b00
{
    if (old && (m_texture ? m_texture : m_geometry->m_texture) != old)
        return;
    EResource *resource;
    if (texture)
        resource = g_game->m_resources->Get(texture);
    else
        resource = g_game->m_resources->Get(m_geometry->m_texture);
    if (!resource)
        return;
    if (!keepFlags) {
        if (resource->MayBeTransparent())
            m_geometry->m_flags |= 1;
        else
            m_geometry->m_flags &= ~1;
    }
    if (resource->HasTransparentPoints())
        m_geometry->m_flags |= 0x400;
    else
        m_geometry->m_flags &= ~0x400;
    if (resource->m_name) {
        m_geometry->m_channel = g_game->FindTextureChannel(resource->m_name);
        if (m_geometry->m_channel != -1)
            g_game->SetChannelSize(m_geometry->m_channel, g_game->m_resources->GetTexture(texture, 0));
    }
    m_texture = texture;
}

// NONE goes back to the animation of the texture.
void EMeshFragment::SetTextureAnim(int playMode, float startTime, int loopFrame) // 0x00447cc0
{
    if (playMode != EAnimTexture::NONE && !m_anim) {
        m_anim = new EAnimTexture;
        EResource *resource = g_game->m_resources->Get(m_texture ? m_texture : m_geometry->m_texture);
        if (resource && resource->m_anim)
            *m_anim = *resource->m_anim;
    } else if (playMode == EAnimTexture::NONE) {
        if (m_anim) {
            delete m_anim;
            m_anim = 0;
        }
        return;
    }
    m_anim->m_playMode = playMode;
    m_anim->m_startTime = startTime;
    switch (playMode) {
    case EAnimTexture::LOOP:
    case EAnimTexture::ONCE:
    case EAnimTexture::PING_PONG:
    case EAnimTexture::PING_PONG_TO_START:
    case EAnimTexture::PING_PONG_TO_END:
        m_anim->m_frame = 0.0f;
        m_anim->m_forward = true;
        break;
    case EAnimTexture::INTRO_LOOP:
        m_anim->m_frame = 0.0f;
        if (loopFrame >= 0 && loopFrame < m_anim->m_frameCount)
            m_anim->m_loopFrame = loopFrame;
        else if (loopFrame < m_anim->m_frameCount)
            m_anim->m_loopFrame = m_anim->m_frameCount - 1;
        m_anim->m_forward = true;
        break;
    case EAnimTexture::PING_PONG_ONCE:
        m_anim->m_frame = m_anim->m_frameCount - 1;
        m_anim->m_forward = false;
        break;
    }
}

// Uses the geometry of another fragment.
EMeshFragment *EMeshFragment::ShareGeometry(EMeshFragment *other) // 0x00447a40
{
    SetGeometry(other->m_geometry);
    m_shared = other;
    return this;
}

void EMeshFragment::ClearTexture() // 0x00447a70
{
    if (!m_shared)
        m_texture = 0;
}

int EMeshFragment::GetTexturePlayMode() // 0x00447c90
{
    if (m_anim)
        return m_anim->m_playMode;
    else
        return EAnimTexture::NONE;
}

void EMeshFragment::DrawCoyote() // 0x0044d540
{
}

void EMeshFragment::Invalidate() // 0x0044d790
{
    if (m_44 && !g_game->m_92)
        m_44->m_cachedFrame = -1;
    if (m_48)
        m_48->m_cachedFrame = -1;
}

bool EMeshFragment::IsTransparent() // 0x0044d8f0
{
    unsigned int any = 0x40f001;
    unsigned int without = 0xa0000000;
    unsigned int state = m_geometry->m_flags;
    if (state & 0x400)
        state &= ~1;
    if (state & 0x200)
        state &= ~0x6000;
    return (state & 0x40f001) && !(state & 0xa0000000);
}

bool EMeshFragment::HasFlag200() // 0x0044d9c0
{
    return (m_geometry->m_flags & 0x200) != 0;
}

EFragmentGeometry *ELightmaps::NewGeometry() // 0x004559a0
{
    unsigned int newId = ElementNew();
    EFragmentGeometry *element = ElementGet(newId);
    return element;
}

void ELightmaps::DeleteGeometry(EFragmentGeometry *geometry) // 0x004559d0
{
    ElementDelete(geometry);
}

bool FragmentGoesAfter(EMeshFragment *a, EMeshFragment *b) // 0x00454000
{
    EMeshFragment *left = a;
    EMeshFragment *newSecond = b;
    bool lastOne = (left->m_flags & 8) != 0;
    bool secondLast = (newSecond->m_flags & 8) != 0;
    if (lastOne != secondLast)
        return lastOne > secondLast;
    else if (!lastOne)
        return left->m_sortDistance > newSecond->m_sortDistance;
    else
        return left->m_sortDistance < newSecond->m_sortDistance;
}

void EMeshFragment::Invalidate40() // 0x0044d750
{
    m_flags &= ~0x20000;
    if (m_40)
        m_40->Clear();
}

void EMeshFragment::InvalidateAll() // 0x0044d7e0
{
    Invalidate40();
    Invalidate();
}

bool EMeshFragment::NeedsBlending() // 0x0044d970
{
    return IsTransparent() || m_color.a != 1.0;
}

bool EMeshFragment::HasFlag400() // 0x0044d9f0
{
    return !!(m_geometry->m_flags & 0x400);
}

bool EMeshFragment::HasFlags6000() // 0x0044da20
{
    return !!(m_geometry->m_flags & 0x6000);
}

float EMeshFragment::GetGlow() // 0x0044da50
{
    float value = m_geometry->m_glow;
    if (m_entity)
        value = Max(m_entity->GetGlow(), value);
    return value;
}

// The one of the level, if the fragment has none.
void *EMeshFragment::GetEnvironmentMap() // 0x0044dab0
{
    if (m_geometry->m_environmentMap && *m_geometry->m_environmentMap)
        return *m_geometry->m_environmentMap;
    else
        return g_game->m_levels->GetLevel()->m_environmentMap;
}

Vector2 EMeshFragment::GetTexCoordVel() // 0x0044edf0
{
    Vector2 velocity = m_geometry->m_texCoordVel;
    if (m_entity)
        velocity += m_entity->GetTexCoordVel();
    return velocity;
}

bool EMeshFragment::IsSkinnedWithFlag20() // 0x0044ef20
{
    return (m_geometry->m_kind & 8) && m_entity->TestSimFlag(0x20);
}

bool EMeshFragment::IsMorphedWithFlag20() // 0x0044ef70
{
    return (m_geometry->m_kind & 1) && m_entity->TestSimFlag(0x20);
}

int EMeshFragment::GetGlossMode(bool next) // 0x0044efc0
{
    int mode = m_geometry->m_glossMode;
    if (mode && !IsSkinnedWithFlag20() && (mode != 4 || !IsMorphedWithFlag20()))
        mode = 0;
    if (next)
        mode++;
    return mode;
}

void EMeshFragment::PrepareSkin() // 0x00452a80
{
    m_skin->SetBones(m_mesh, m_geometry->m_bones);
}

EFragmentSkin::EFragmentSkin() // 0x00453ec0
{
    (Vector3 &)m_data.m_0 = g_soundOrigin;
    (Vector3 &)m_data.m_c = g_soundOrigin;
    m_bones = 0;
    m_count = 0;
}

EFragmentSkin::~EFragmentSkin() // 0x00453f60
{
    operator delete(m_bones);
}

void EFragmentSkin::SetBones(ETriggerA8 *mesh, EFragmentBones *bones) // 0x00453f80
{
    m_count = bones->m_count;
    m_bones = (EBone **)operator new(m_count * sizeof(EBone *));
    for (unsigned int i = 0; i < m_count; i++)
        m_bones[i] = mesh->GetBoneByNumber(bones->m_numbers[i]);
}

// The highest four bits of a number tell which skeleton of the mesh has the bone.
EBone *EJoint::GetBone(unsigned short number) // 0x0049a9b0
{
    unsigned int index = number & 0xfff;
    if (index >= m_data->m_numBones)
        return 0;
    return &m_bones[index];
}

EBone *ETriggerA8::GetBoneByNumber(unsigned short number) // 0x00438f30
{
    unsigned short skeleton = number >> 12;
    if (skeleton < m_joints.GetCount())
        return m_joints[skeleton]->GetBone(number & 0xfff);
    return 0;
}

ELightmaps::ELightmaps() // 0x00455950
    : EDataArray<EFragmentGeometry>("Model Frags", 2252, 0, 7)
{
}

ELightmaps::~ELightmaps() // 0x00455980
{
}

EBox EMeshFragment::GetWorldBox() // 0x0044d800
{
    if (!(m_flags & 0x20000)) {
        EAABB box = GetLocalBox();
        *(EAABB *)&m_box = box.Transform(m_mesh->GetWorldMatrix());
        m_flags |= 0x20000;
    }
    return m_box;
}
