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
    void SetBones(EMesh *mesh, EFragmentBones *bones);    // 0x00453f80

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
    EVec2 m_texCoordVel;          // 0x48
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
    struct EMeshFrag *m_shared; // 0x08, owner of the geometry if it is another one
};

struct EMeshFrag : public EFragmentBase {
    EMeshFrag();                                // 0x004475b0
    virtual ~EMeshFrag();                       // 0x004476e0
    POOL_ELEMENT_DELETE

    EMeshFrag *SetGeometry(EFragmentGeometry *geometry);  // 0x00447840
    EMeshFrag *ShareGeometry(EMeshFrag *other);
    void DestroyInstance();
    void SetBaseTexture(void *texture, void *old, bool keepFlags);  // 0x00447b00
    int GetTexturePlayMode();
    void SetTexturePlayMode(int playMode, float startTime, int loopFrame);
    bool Read(class EStream *in, int version, int c, int d);
    void createBonePalette();                             // 0x00452a80
    void Render();                             // 0x0044a170
    void RenderConstantColor(const Color &color, int unknown);    // 0x0044bb70
    void RenderZBufferOnly();                                   // 0x0044c040
    void RenderStencilOnly(int unknown);                  // 0x0044c500
    void RenderDistortion(int a, int b, bool c);      // 0x0044cfd0
    void RenderCoyote();
    void RenderBasic(int a, int b);                   // 0x0044d550
    void InvalidateCachedLights();
    void InvalidateCachedData();
    void InvalidateCachedPositions();
    bool IsTransparent();
    bool IsAlphaBlended();
    bool IsAdditiveBlended();
    bool IsBinaryAlpha();
    bool IsEdgeAlpha();
    float GetGlareIntensity();
    void *GetReflectionTexture();
    EVec2 GetTexCoordVel();
    bool HasActiveAnims();
    bool HasActiveBlendAnims();
    int GetGeomShader(bool next);
    void Preprocess(float time);            // 0x00448c90

    unsigned int m_dataId;          // 0x0c
    EFragmentGeometry *m_geometry;  // 0x10
    EMesh *m_mesh;             // 0x14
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
class EMeshFragManager {
public:
    enum { NUM_LISTS = 4, MAX_FRAGMENTS = 3276, NUM_DUMMY_VERTICES = 0x2000 };

    EMeshFragManager();
    ~EMeshFragManager();
    void Shrink(bool toFit);
    EMeshFrag *New();
    void Delete(EMeshFrag *fragment);
    void Add(EMeshFrag *fragment);
    void Clear();
    void Sort(float time);
    void DrawDefault(int list);
    void DrawZ(int list);
    void DrawEntityDefault(EMeshEntity *entity);
    void DrawEntityBasic(EMeshEntity *entity);
    void DrawMeshEntityConstantColor(EMeshEntity *entity, const Color &color, int unknown, bool onlyTransparent);
    void DrawMeshEntityZBufferOnly(EMeshEntity *entity);
    void DrawMeshEntityStencilOnly(EMeshEntity *entity, int unknown, bool onlyTransparent);
    void DrawMeshEntityDistortion(EMeshEntity *entity, int a, int b, bool c);
    void DrawMeshEntityCoyote(EMeshEntity *entity);
    EMeshFrag *Get(int list, int index);
    int GetLastVisibleCount(int list);
    void ClearInlineEntityFlags();
    void CreateDummyBlendVBs();

    EDataArray<EMeshFrag> *m_pool;      // 0x00
    unsigned int m_ids[NUM_LISTS][MAX_FRAGMENTS];   // 0x04
    int m_counts[NUM_LISTS];                // 0xccc4
    int m_lastCounts[NUM_LISTS];            // 0xccd4, of the frame before
    unsigned int m_dummyBlend;              // 0xcce4
    unsigned int m_dummySkin;               // 0xcce8
};

#endif
