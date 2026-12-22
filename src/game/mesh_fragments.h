// The fragments of meshes: each one has one texture and is drawn at once. The name "Mesh Fragments"
// is original, the names of the members and functions are provisional.
#ifndef MESH_FRAGMENTS_H
#define MESH_FRAGMENTS_H

#include "engine.h"
#include "classes.h"
#include "geometry.h"

struct EFragmentSkinData {
    EZeroVector3 m_0;               // 0x00
    EZeroVector3 m_c;               // 0x0c
};

// The bones that move the vertices of a fragment.
struct EFragmentBones {
    unsigned short *m_numbers;      // 0x00, places in the list of the model
    char pad4[0xc - 4];
    unsigned short m_count;         // 0x0c
};

struct EFragmentSkin {
    EFragmentSkin();                // 0x00453ec0
    ~EFragmentSkin();               // 0x00453f60
    void SetBones(ETriggerA8 *mesh, EFragmentBones *bones);    // 0x00453f80

    EFragmentSkinData m_data;       // 0x00
    struct EBone **m_bones;         // 0x18, owned
    unsigned short m_count;         // 0x1c
};

// Moves single vertices.
struct EFragmentMorph {
    char pad0[4];
    unsigned char m_flags;          // 0x04
    char pad5[0x2c - 5];
    void *m_vertices;               // 0x2c
};

// What the fragments of all copies of a model share.
struct EFragmentGeometry {
    EFragmentGeometry();            // 0x00455a00
    ~EFragmentGeometry();           // 0x00455bf0
    bool Load(class EStream *in, int version, int c, int d);    // 0x004578e0
    POOL_ELEMENT_DELETE

    unsigned int m_dataId;          // 0x00
    struct EModel *m_model;         // 0x04
    char pad8[0x20 - 0x8];
    unsigned short m_numVertices;   // 0x20
    char pad22[0x26 - 0x22];
    short m_channel;                // 0x26, drawn by another camera; -1 for a file
    void *m_texture;                // 0x28
    char pad2c[0x48 - 0x2c];
    Vector2 m_texCoordVel;          // 0x48
    char pad50[0x5c - 0x50];
    Color m_color;                  // 0x5c
    int m_glossMode;                // 0x6c, provisional name
    float m_glow;                   // 0x70, provisional name
    EFragmentSkinData m_skin;       // 0x74
    char pad8c[0x98 - 0x8c];
    void **m_environmentMap;        // 0x98, provisional name
    EFragmentBones *m_bones;        // 0x9c
    EFragmentMorph *m_morph;        // 0xa0
    unsigned int m_kind;            // 0xa4, copied to the flags of the fragment
    unsigned int m_flags;           // 0xa8
};

struct EFragmentBase {
    EFragmentBase() { m_4 = 0; m_shared = 0; }
    virtual ~EFragmentBase() {}

    int m_4;                        // 0x04
    struct EMeshFragment *m_shared; // 0x08, owner of the geometry if it is another one
};

struct EMeshFragment : public EFragmentBase {
    EMeshFragment();                                // 0x004475b0
    virtual ~EMeshFragment();                       // 0x004476e0
    POOL_ELEMENT_DELETE

    EMeshFragment *SetGeometry(EFragmentGeometry *geometry);  // 0x00447840
    EMeshFragment *ShareGeometry(EMeshFragment *other);
    void ClearTexture();
    void SetBaseTexture(void *texture, void *old, bool keepFlags);  // 0x00447b00
    int GetTexturePlayMode();
    void SetTextureAnim(int playMode, float startTime, int loopFrame);
    bool Load(class EStream *in, int version, int c, int d);
    void PrepareSkin();                             // 0x00452a80
    void DrawDefault();                             // 0x0044a170
    void DrawConstantColor(const Color &color, int unknown);    // 0x0044bb70
    void DrawZ();                                   // 0x0044c040
    void DrawStencil(int unknown);                  // 0x0044c500
    void DrawDistortion(int a, int b, bool c);      // 0x0044cfd0
    void DrawCoyote();
    void DrawBasic(int a, int b);                   // 0x0044d550
    const EAABB &GetLocalBox()
    {
        const EAABB *box = m_skin ? (EAABB *)m_skin : (EAABB *)&m_geometry->m_skin;
        return *box;
    }
    EBox GetWorldBox();                             // 0x0044d800, provisional name
    void Invalidate();
    void InvalidateAll();
    void Invalidate40();
    bool IsTransparent();
    bool NeedsBlending();
    bool HasFlag200();
    bool HasFlag400();
    bool HasFlags6000();
    float GetGlow();
    void *GetEnvironmentMap();
    Vector2 GetTexCoordVel();
    bool IsSkinnedWithFlag20();
    bool IsMorphedWithFlag20();
    int GetGlossMode(bool next);
    void UpdateSortDistance(float time);            // 0x00448c90

    unsigned int m_dataId;          // 0x0c
    EFragmentGeometry *m_geometry;  // 0x10
    ETriggerA8 *m_mesh;             // 0x14
    EMeshEntity *m_entity;          // 0x18
    unsigned int m_frame;           // 0x1c, frame in which it was last put on a list
    unsigned int m_vertices;        // 0x20
    unsigned int m_skinVertices;    // 0x24
    Color m_color;                  // 0x28
    float m_sortDistance;           // 0x38
    float m_3c;                     // 0x3c
    struct ECollisionMesh *m_40;                     // 0x40
    struct ECollisionMesh *m_44;    // 0x44
    struct ECollisionMesh *m_48;    // 0x48
    EBox m_box;                     // 0x4c
    EFragmentSkin *m_skin;          // 0x64, owned
    EAnimTexture *m_anim;           // 0x68
    void *m_texture;                // 0x6c, replaces the one of the geometry
    unsigned int m_flags;           // 0x70
};

struct ESkinWeight {
    int m_bone;                     // 0x00
    float m_weight;                 // 0x04
};

// The fragments that are drawn in this frame, in four lists.
class EMeshFragmentList {
public:
    enum { NUM_LISTS = 4, MAX_FRAGMENTS = 3276, NUM_DUMMY_VERTICES = 0x2000 };

    EMeshFragmentList();
    ~EMeshFragmentList();
    void Shrink(bool toFit);
    EMeshFragment *New();
    void Delete(EMeshFragment *fragment);
    void Add(EMeshFragment *fragment);
    void Clear();
    void Sort(float time);
    void DrawDefault(int list);
    void DrawZ(int list);
    void DrawEntityDefault(EMeshEntity *entity);
    void DrawEntityBasic(EMeshEntity *entity);
    void DrawEntityConstantColor(EMeshEntity *entity, const Color &color, int unknown, bool onlyTransparent);
    void DrawEntityZ(EMeshEntity *entity);
    void DrawEntityStencil(EMeshEntity *entity, int unknown, bool onlyTransparent);
    void DrawEntityDistortion(EMeshEntity *entity, int a, int b, bool c);
    void DrawEntityCoyote(EMeshEntity *entity);
    EMeshFragment *Get(int list, int index);
    int GetCount(int list);
    void ClearEntityFlags();
    void CreateDummyVertices();

    EDataArray<EMeshFragment> *m_pool;      // 0x00
    unsigned int m_ids[NUM_LISTS][MAX_FRAGMENTS];   // 0x04
    int m_counts[NUM_LISTS];                // 0xccc4
    int m_lastCounts[NUM_LISTS];            // 0xccd4, of the frame before
    unsigned int m_dummyBlend;              // 0xcce4
    unsigned int m_dummySkin;               // 0xcce8
};

#endif
