// Lookups in the id pools (EDataArray) of the resource, light and camera path managers,
// reconstructed from the supported Steam PE32.
#include "engine.h"
#include "classes.h"
#include "pool_elements.h"

EResource *EResourceManager::Get(void *handle) // 0x00481b40
{
    return m_resources->ElementGet((unsigned int)(size_t)handle);
}

EResource *EResourceManager::GetById(int id) // 0x00482490
{
    int i = 0;
    EResource *resource;
    for (resource = &m_resources->m_data[i]; i <= m_resources->m_lastIndex; i++, resource++) {
        if (!m_resources->ElementIsUsed(resource))
            continue;
        if (*(int *)resource->m_data == id)
            return resource;
    }
    return 0;
}

ELight *ELightManager::Get(unsigned int handle) // 0x0042cb10
{
    if (!handle)
        return 0;
    return m_lights->ElementGet(handle);
}

void *ECameraPathManager::Find(unsigned int ref) // 0x004d4ab0
{
    ECameraPath *path = ElementTryToGet(ref);
    return path;
}

// Pools whose owners are mostly not identified yet. An unknown element type is named
// by its size, plus its constructor where several share a size. Next to each type are
// the addresses of its constructor and destructor. Only the id is known of most.
#define POOL_ELEMENT(name, size) \
    struct EPoolElement##name { \
        EPoolElement##name(); \
        ~EPoolElement##name(); \
        POOL_ELEMENT_DELETE \
        unsigned int m_dataId; \
        char pad[size - 4]; \
    }

// no destructor
#define POOL_ELEMENT_CTOR(name, size) \
    struct EPoolElement##name { \
        EPoolElement##name(); \
        unsigned int m_dataId; \
        char pad[size - 4]; \
    }

// cleared by its constructor
#define POOL_ELEMENT_ZEROED(name, size) \
    struct EPoolElement##name { \
        EPoolElement##name() { memset(this, 0, sizeof(*this)); } \
        ~EPoolElement##name() {} \
        POOL_ELEMENT_DELETE \
        unsigned int m_dataId; \
        char pad[size - 4]; \
    }

struct EZeroVector : public Vector3 {
    EZeroVector() { z = 0.0f; y = 0.0f; x = 0.0f; }
};

POOL_ELEMENT(0x54, 0x54);                       // 0x0042e820, 0x0042e890
POOL_ELEMENT(0xac, 0xac);                       // 0x00455a00, 0x00455bf0
POOL_ELEMENT(0x90, 0x90);                       // 0x00475fb0, 0x00476040
POOL_ELEMENT(0xb0, 0xb0);                       // 0x00478f90, 0x00479060
POOL_ELEMENT(0x194, 0x194);                     // 0x00637ca0, 0x00637d50
POOL_ELEMENT(0x154, 0x154);                     // 0x0066f470, 0x0066f4b0
POOL_ELEMENT_CTOR(0x520, 0x520);                // 0x0066e100
POOL_ELEMENT_ZEROED(0x2c, 0x2c);
POOL_ELEMENT(0x4c_67d1e0, 0x4c);                // 0x0067d1e0, 0x0067d210
POOL_ELEMENT_CTOR(0x14_68fe60, 0x14);           // 0x0068fe60

struct EPoolElement0x10_615c60 {
    EPoolElement0x10_615c60();
    unsigned int m_dataId;          // 0x00
    float m_4;                      // 0x04
    char pad8[0x10 - 8];
};

struct EPoolElement0x10_68f4e0 {
    EPoolElement0x10_68f4e0();
    ~EPoolElement0x10_68f4e0();
    POOL_ELEMENT_DELETE

    unsigned int m_dataId;          // 0x00
    void *m_buffer;                 // 0x04, owned
    int m_8;                        // 0x08
    char padc[0x10 - 0xc];
};

// The object behind g_poolDevice is not identified. Only the slot that releases a
// handle (vtable offset 0x68) is known; the names are provisional.
class EPoolDevice {
public:
    virtual void Unknown00(); virtual void Unknown04(); virtual void Unknown08(); virtual void Unknown0c();
    virtual void Unknown10(); virtual void Unknown14(); virtual void Unknown18(); virtual void Unknown1c();
    virtual void Unknown20(); virtual void Unknown24(); virtual void Unknown28(); virtual void Unknown2c();
    virtual void Unknown30(); virtual void Unknown34(); virtual void Unknown38(); virtual void Unknown3c();
    virtual void Unknown40(); virtual void Unknown44(); virtual void Unknown48(); virtual void Unknown4c();
    virtual void Unknown50(); virtual void Unknown54(); virtual void Unknown58(); virtual void Unknown5c();
    virtual void Unknown60(); virtual void Unknown64();
    virtual int ReleaseHandle(void *handle);
};
extern EPoolDevice *g_poolDevice;   // 0x007932f8
extern int g_poolDeviceResult;      // 0x007932c0

EResource::EResource() // 0x00428940
{
    m_data = 0;
    m_8 = 0;
    m_name = 0;
    m_anim = 0;
    m_14 = -1.0f;
    m_18 = -1;
    m_1c = -1;
    m_20 = 0;
    m_flags = 0;
}

EResource::~EResource() // 0x004289b0
{
    delete[] (EMemStorage *)m_data;
    m_data = 0;
    delete[] (EMemStorage *)m_8;
    m_8 = 0;
    delete[] (EMemStorage *)m_anim;
    m_anim = 0;
    delete[] (EMemStorage *)m_name;
    m_name = 0;
}

ECameraPath::ECameraPath() // 0x004d3740
{
    m_4 = 0.0f;
    m_8.Set(-1.0f, -1.0f);
    m_points = 0;
    m_20 = 0;
    m_24 = false;
}

ECameraPath::~ECameraPath() // 0x004d37a0
{
    delete[] (EMemStorage *)m_points;
    m_points = 0;
}

EPoolElement0x34::EPoolElement0x34() : m_items(15, false) // 0x00628d00
{
    m_20 = 0;
    m_24 = 0;
    m_28 = 0;
    m_2c = 0;
    m_c.Set(0.0f, 0.0f);
}

EPoolElement0x10_615c60::EPoolElement0x10_615c60() // 0x00615c60
{
    m_4 = 0.0f;
}

EPoolElement0x10_68f4e0::EPoolElement0x10_68f4e0() // 0x0068f4e0
{
    m_8 = -1;
}

EPoolElement0x10_68f4e0::~EPoolElement0x10_68f4e0() // 0x0068f500
{
    delete[] (EMemStorage *)m_buffer;
    m_buffer = 0;
}

EPoolElement0x10_68f530::EPoolElement0x10_68f530() // 0x0068f530
{
    m_handle = 0;
    m_buffer = 0;
    m_d = false;
}

EPoolElement0x10_68f530::~EPoolElement0x10_68f530() // 0x0068f560
{
    if (m_handle)
        g_poolDeviceResult = g_poolDevice->ReleaseHandle(m_handle);
    delete[] (EMemStorage *)m_buffer;
    m_buffer = 0;
}

EPoolElement0x28_68f600::EPoolElement0x28_68f600() // 0x0068f600
{
    m_4 = 0;
    m_8 = 0;
    m_c = 0;
    m_10 = 0;
    m_14 = false;
    m_18 = -1;
    m_1c = 0;
    m_buffer20 = 0;
    m_buffer24 = 0;
}

EPoolElement0x28_68f600::~EPoolElement0x28_68f600() // 0x0068f670
{
    m_1c = 0;
    delete[] (EMemStorage *)m_buffer24;
    m_buffer24 = 0;
    delete[] (EMemStorage *)m_buffer20;
    m_buffer20 = 0;
}

struct EPoolElement0x44 {
    EPoolElement0x44() { memset(this, 0, sizeof(*this)); }  // 0x00429c90
    ~EPoolElement0x44() {}
    POOL_ELEMENT_DELETE

    unsigned int m_dataId;          // 0x00
    char pad4[4];
    EZeroVector m_8;                // 0x08
    char pad14[0x1c - 0x14];
    EZeroVector m_1c;               // 0x1c
    char pad28[0x34 - 0x28];
    EZeroVector m_34;               // 0x34
    char pad40[4];
};

struct EPoolElement0x48 {
    EPoolElement0x48() { memset(this, 0, sizeof(*this)); }  // 0x0047e1d0
    ~EPoolElement0x48() {}
    POOL_ELEMENT_DELETE

    unsigned int m_dataId;          // 0x00
    char pad4[0x24 - 4];
    Vector2 m_24[4];                // 0x24
    char pad44[4];
};

struct EPoolElement0x4c {
    EPoolElement0x4c() { memset(this, 0, sizeof(*this)); }  // 0x0047fad0
    ~EPoolElement0x4c() {}
    POOL_ELEMENT_DELETE

    unsigned int m_dataId;          // 0x00
    char pad4[0x1c - 4];
    EZeroVector m_1c[4];            // 0x1c
};

// wraps an object of 0x48 bytes at offset 8
struct EPoolItem48fbb0 {
    EPoolItem48fbb0();              // 0x0040b360
    ~EPoolItem48fbb0();             // 0x0040b430
    char pad0[0x48];
};
struct EPoolElement0x50 {
    EPoolElement0x50() {}
    ~EPoolElement0x50() {}
    POOL_ELEMENT_DELETE

    unsigned int m_dataId;          // 0x00
    char pad4[4];
    EPoolItem48fbb0 m_item;         // 0x08
};

struct EPoolElement0x204 {
    EPoolElement0x204() { m_text[0] = 0; m_text[sizeof(m_text) - 1] = 0; }
    unsigned int m_dataId;          // 0x00
    char m_text[0x100];             // 0x04
    char pad104[0x204 - 0x104];
};

struct EPoolElement0x34_626ab0 {
    EPoolElement0x34_626ab0()
    {
        m_20 = 0;
        m_2c = 0;
        m_24 = 0.0f;
        m_28 = 0.0f;
        m_4 = 0;
        m_30 = 0;
    }
    unsigned int m_dataId;          // 0x00
    int m_4;                        // 0x04
    char pad8[0x20 - 8];
    int m_20;                       // 0x20
    float m_24;                     // 0x24
    float m_28;                     // 0x28
    int m_2c;                       // 0x2c
    int m_30;                       // 0x30
};

// virtual destructor first, so the id moves to 0x0c
struct EPoolElement0x74 {
    EPoolElement0x74();             // 0x004475b0
    virtual ~EPoolElement0x74();
    POOL_ELEMENT_DELETE

    char pad4[0xc - 4];
    unsigned int m_dataId;          // 0x0c
    char pad10[0x74 - 0x10];
};

struct EPoolElement0xc { char pad0[8]; unsigned int m_dataId; };    // id at 0x08

// EDecal
template EDataArray<EDecal>::EDataArray(const char *name, int capacity, int flags, int category); // 0x0041b8c0
template void EDataArray<EDecal>::Dispose(); // 0x0041b990
template unsigned int EDataArray<EDecal>::ElementNew(); // 0x0041ba30
template void EDataArray<EDecal>::ElementDelete(EDecal *element); // 0x0041bc00
template void EDataArray<EDecal>::ElementDeleteAll(); // 0x0041bce0
template void EDataArray<EDecal>::ElementDeleteByID(unsigned int id); // 0x0041bcb0
template EDecal *EDataArray<EDecal>::ElementGet(unsigned int id); // 0x0041bdd0
template EDecal *EDataArray<EDecal>::ElementTryToGet(unsigned int id); // 0x0041bd90
template void EDataArray<EDecal>::SortIds(unsigned int *ids, int count, bool (*inOrder)(EDecal *, EDecal *)); // 0x0041be00
template bool EDataArray<EDecal>::SetCapacity(int capacity, bool force); // 0x0041bf70
template void EDataArray<EDecal>::ResetCapacity(bool force); // 0x0041bf40

// ELight
template EDataArray<ELight>::EDataArray(const char *name, int capacity, int flags, int category); // 0x0042dc00
template void EDataArray<ELight>::Dispose(); // 0x0042dcd0
template unsigned int EDataArray<ELight>::ElementNew(); // 0x0042dd80
template void EDataArray<ELight>::ElementDelete(ELight *element); // 0x0042df60
template ELight *EDataArray<ELight>::ElementGet(unsigned int id); // 0x0042e010
template ELight *EDataArray<ELight>::ElementTryToGet(unsigned int id); // 0x0042e040

// EResource
template void EDataArray<EResource>::Dispose(); // 0x00484c80
template unsigned int EDataArray<EResource>::ElementNew(); // 0x00484d20
template void EDataArray<EResource>::ElementDelete(EResource *element); // 0x00484ef0
template bool EDataArray<EResource>::SetCapacity(int capacity, bool force); // 0x00507f80
template void EDataArray<EResource>::ResetCapacity(bool force); // 0x00507b80

// ECameraPath
template void EDataArray<ECameraPath>::ElementDeleteByID(unsigned int id); // 0x005470c0
template void EDataArray<ECameraPath>::Dispose(); // 0x0050ae00
template unsigned int EDataArray<ECameraPath>::ElementNew(); // 0x00546ef0
template void EDataArray<ECameraPath>::ElementDelete(ECameraPath *element); // 0x00507370

// EPoolElement0x54
template EDataArray<EPoolElement0x54>::EDataArray(const char *name, int capacity, int flags, int category); // 0x0042fb20
template void EDataArray<EPoolElement0x54>::Dispose(); // 0x0042fbf0
template unsigned int EDataArray<EPoolElement0x54>::ElementNew(); // 0x0042fc90
template void EDataArray<EPoolElement0x54>::ElementDeleteAll(); // 0x0042fe60
template EPoolElement0x54 *EDataArray<EPoolElement0x54>::ElementGet(unsigned int id); // 0x0042ff10
template EPoolElement0x54 *EDataArray<EPoolElement0x54>::ElementTryToGet(unsigned int id); // 0x00430080
template void EDataArray<EPoolElement0x54>::SortIds(unsigned int *ids, int count, bool (*inOrder)(EPoolElement0x54 *, EPoolElement0x54 *)); // 0x0042ff40

// EPoolElement0xac
template EDataArray<EPoolElement0xac>::EDataArray(const char *name, int capacity, int flags, int category); // 0x0045a610
template void EDataArray<EPoolElement0xac>::Dispose(); // 0x0045a6e0
template unsigned int EDataArray<EPoolElement0xac>::ElementNew(); // 0x0045a790
template void EDataArray<EPoolElement0xac>::ElementDelete(EPoolElement0xac *element); // 0x0045a970
template EPoolElement0xac *EDataArray<EPoolElement0xac>::ElementGet(unsigned int id); // 0x0045aa20
template EPoolElement0xac *EDataArray<EPoolElement0xac>::ElementTryToGet(unsigned int id); // 0x0045aa50
template bool EDataArray<EPoolElement0xac>::SetCapacity(int capacity, bool force); // 0x00454600
template void EDataArray<EPoolElement0xac>::ResetCapacity(bool force); // 0x00454800

// EPoolElement0x90
template EDataArray<EPoolElement0x90>::EDataArray(const char *name, int capacity, int flags, int category); // 0x00478950
template void EDataArray<EPoolElement0x90>::Dispose(); // 0x00478a20
template unsigned int EDataArray<EPoolElement0x90>::ElementNew(); // 0x00478ad0
template void EDataArray<EPoolElement0x90>::ElementDeleteAll(); // 0x00478cb0
template EPoolElement0x90 *EDataArray<EPoolElement0x90>::ElementGet(unsigned int id); // 0x00478d60
template EPoolElement0x90 *EDataArray<EPoolElement0x90>::ElementTryToGet(unsigned int id); // 0x00478dc0
template bool EDataArray<EPoolElement0x90>::SetCapacity(int capacity, bool force); // 0x00478e10
template void EDataArray<EPoolElement0x90>::ResetCapacity(bool force); // 0x00478d90

// EPoolElement0xb0
template EDataArray<EPoolElement0xb0>::EDataArray(const char *name, int capacity, int flags, int category); // 0x0047a810
template void EDataArray<EPoolElement0xb0>::Dispose(); // 0x0047a8e0
template unsigned int EDataArray<EPoolElement0xb0>::ElementNew(); // 0x0047a990
template void EDataArray<EPoolElement0xb0>::ElementDeleteAll(); // 0x0047ab70
template EPoolElement0xb0 *EDataArray<EPoolElement0xb0>::ElementGet(unsigned int id); // 0x0047ac20
template EPoolElement0xb0 *EDataArray<EPoolElement0xb0>::ElementTryToGet(unsigned int id); // 0x0047ac80
template bool EDataArray<EPoolElement0xb0>::SetCapacity(int capacity, bool force); // 0x0047acd0
template void EDataArray<EPoolElement0xb0>::ResetCapacity(bool force); // 0x0047ac50

// EPoolElement0x194
template EDataArray<EPoolElement0x194>::EDataArray(const char *name, int capacity, int flags, int category); // 0x0064a460
template void EDataArray<EPoolElement0x194>::Dispose(); // 0x0064a530
template unsigned int EDataArray<EPoolElement0x194>::ElementNew(); // 0x0064a5e0
template void EDataArray<EPoolElement0x194>::ElementDeleteAll(); // 0x0064a7c0
template EPoolElement0x194 *EDataArray<EPoolElement0x194>::ElementGet(unsigned int id); // 0x0064a8c0
template EPoolElement0x194 *EDataArray<EPoolElement0x194>::ElementTryToGet(unsigned int id); // 0x0064a870

// EPoolElement0x154
template EDataArray<EPoolElement0x154>::EDataArray(const char *name, int capacity, int flags, int category); // 0x00671270
template void EDataArray<EPoolElement0x154>::Dispose(); // 0x00671340
template unsigned int EDataArray<EPoolElement0x154>::ElementNew(); // 0x006713f0
template void EDataArray<EPoolElement0x154>::ElementDelete(EPoolElement0x154 *element); // 0x006715d0
template EPoolElement0x154 *EDataArray<EPoolElement0x154>::ElementGet(unsigned int id); // 0x00671680
template EPoolElement0x154 *EDataArray<EPoolElement0x154>::ElementTryToGet(unsigned int id); // 0x00671aa0

// EPoolElement0x520
template EDataArray<EPoolElement0x520>::EDataArray(const char *name, int capacity, int flags, int category); // 0x006716b0
template unsigned int EDataArray<EPoolElement0x520>::ElementNew(); // 0x00671780
template EPoolElement0x520 *EDataArray<EPoolElement0x520>::ElementGet(unsigned int id); // 0x00671a70
template EPoolElement0x520 *EDataArray<EPoolElement0x520>::ElementTryToGet(unsigned int id); // 0x00671a20

// EPoolElement0x1c
template EDataArray<EPoolElement0x1c>::EDataArray(const char *name, int capacity, int flags, int category); // 0x006916a0
template void EDataArray<EPoolElement0x1c>::Dispose(); // 0x00691770
template unsigned int EDataArray<EPoolElement0x1c>::ElementNew(); // 0x00691810
template void EDataArray<EPoolElement0x1c>::ElementDelete(EPoolElement0x1c *element); // 0x006919e0
template EPoolElement0x1c *EDataArray<EPoolElement0x1c>::ElementGet(unsigned int id); // 0x00691ad0
template EPoolElement0x1c *EDataArray<EPoolElement0x1c>::ElementTryToGet(unsigned int id); // 0x00691a90

// EPoolElement0x2c
template EDataArray<EPoolElement0x2c>::EDataArray(const char *name, int capacity, int flags, int category); // 0x00681060
template void EDataArray<EPoolElement0x2c>::Dispose(); // 0x00681130
template unsigned int EDataArray<EPoolElement0x2c>::ElementNew(); // 0x00688bf0
template void EDataArray<EPoolElement0x2c>::ElementDelete(EPoolElement0x2c *element); // 0x00688dd0
template EPoolElement0x2c *EDataArray<EPoolElement0x2c>::ElementGet(unsigned int id); // 0x0067d730
template EPoolElement0x2c *EDataArray<EPoolElement0x2c>::ElementTryToGet(unsigned int id); // 0x0067db60
template bool EDataArray<EPoolElement0x2c>::SetCapacity(int capacity, bool force); // 0x00681c70
template void EDataArray<EPoolElement0x2c>::ResetCapacity(bool force); // 0x006811d0

// EPoolElement0x34
template unsigned int EDataArray<EPoolElement0x34>::ElementNew(); // 0x0062aad0

// EPoolElement0x18_67d140
template void EDataArray<EPoolElement0x18_67d140>::Dispose(); // 0x00681a00
template unsigned int EDataArray<EPoolElement0x18_67d140>::ElementNew(); // 0x0067d760
template void EDataArray<EPoolElement0x18_67d140>::ElementDelete(EPoolElement0x18_67d140 *element); // 0x006823e0
template void EDataArray<EPoolElement0x18_67d140>::ElementDeleteByID(unsigned int id); // 0x00681aa0
template EPoolElement0x18_67d140 *EDataArray<EPoolElement0x18_67d140>::ElementGet(unsigned int id); // 0x0067d930
template EPoolElement0x18_67d140 *EDataArray<EPoolElement0x18_67d140>::ElementTryToGet(unsigned int id); // 0x0067dba0
template bool EDataArray<EPoolElement0x18_67d140>::SetCapacity(int capacity, bool force); // 0x00681f50
template void EDataArray<EPoolElement0x18_67d140>::ResetCapacity(bool force); // 0x00681590

// EPoolElement0x4c_67d1e0
template void EDataArray<EPoolElement0x4c_67d1e0>::Dispose(); // 0x00681ba0
template unsigned int EDataArray<EPoolElement0x4c_67d1e0>::ElementNew(); // 0x0067d960
template void EDataArray<EPoolElement0x4c_67d1e0>::ElementDelete(EPoolElement0x4c_67d1e0 *element); // 0x00682490
template void EDataArray<EPoolElement0x4c_67d1e0>::ElementDeleteByID(unsigned int id); // 0x00681c40
template EPoolElement0x4c_67d1e0 *EDataArray<EPoolElement0x4c_67d1e0>::ElementGet(unsigned int id); // 0x0067db30
template EPoolElement0x4c_67d1e0 *EDataArray<EPoolElement0x4c_67d1e0>::ElementTryToGet(unsigned int id); // 0x0067dbe0
template bool EDataArray<EPoolElement0x4c_67d1e0>::SetCapacity(int capacity, bool force); // 0x0047f960
template void EDataArray<EPoolElement0x4c_67d1e0>::ResetCapacity(bool force); // 0x0047f8f0

// EPoolElement0x24
template void EDataArray<EPoolElement0x24>::Dispose(); // 0x00681830
template unsigned int EDataArray<EPoolElement0x24>::ElementNew(); // 0x00684110
template void EDataArray<EPoolElement0x24>::ElementDelete(EPoolElement0x24 *element); // 0x006842f0
template bool EDataArray<EPoolElement0x24>::SetCapacity(int capacity, bool force); // 0x00682270
template void EDataArray<EPoolElement0x24>::ResetCapacity(bool force); // 0x00681900

// EPoolElement0x18
template void EDataArray<EPoolElement0x18>::Dispose(); // 0x006814f0
template unsigned int EDataArray<EPoolElement0x18>::ElementNew(); // 0x00684390
template void EDataArray<EPoolElement0x18>::ElementDelete(EPoolElement0x18 *element); // 0x00684570

// EPoolElement0x14
template void EDataArray<EPoolElement0x14>::ElementDelete(EPoolElement0x14 *element); // 0x00684040
template void EDataArray<EPoolElement0x14>::ElementDeleteAll(); // 0x004b5070
template bool EDataArray<EPoolElement0x14>::SetCapacity(int capacity, bool force); // 0x006820c0
template void EDataArray<EPoolElement0x14>::ResetCapacity(bool force); // 0x00681730

// EPoolElement0xc_0
template bool EDataArray<EPoolElement0xc_0>::SetCapacity(int capacity, bool force); // 0x00681de0
template void EDataArray<EPoolElement0xc_0>::ResetCapacity(bool force); // 0x00681370

// EPoolElement0x10_615c60
template void EDataArray<EPoolElement0x10_615c60>::Dispose(); // 0x00626630
template unsigned int EDataArray<EPoolElement0x10_615c60>::ElementNew(); // 0x006266a0
template void EDataArray<EPoolElement0x10_615c60>::ElementDelete(EPoolElement0x10_615c60 *element); // 0x00626d20
template void EDataArray<EPoolElement0x10_615c60>::ElementDeleteAll(); // 0x006268a0

// EPoolElement0x14_68fe60
template void EDataArray<EPoolElement0x14_68fe60>::Dispose(); // 0x00691c50
template unsigned int EDataArray<EPoolElement0x14_68fe60>::ElementNew(); // 0x006901b0
template void EDataArray<EPoolElement0x14_68fe60>::ElementDelete(EPoolElement0x14_68fe60 *element); // 0x00690380
template void EDataArray<EPoolElement0x14_68fe60>::ElementDeleteAll(); // 0x00690410

// EPoolElement0x10_68f4e0
template void EDataArray<EPoolElement0x10_68f4e0>::Dispose(); // 0x006905a0
template unsigned int EDataArray<EPoolElement0x10_68f4e0>::ElementNew(); // 0x00690640
template void EDataArray<EPoolElement0x10_68f4e0>::ElementDelete(EPoolElement0x10_68f4e0 *element); // 0x00690810
template void EDataArray<EPoolElement0x10_68f4e0>::ElementDeleteByID(unsigned int id); // 0x006908c0
template EPoolElement0x10_68f4e0 *EDataArray<EPoolElement0x10_68f4e0>::ElementGet(unsigned int id); // 0x006908f0
template EPoolElement0x10_68f4e0 *EDataArray<EPoolElement0x10_68f4e0>::ElementTryToGet(unsigned int id); // 0x00691b40

// EPoolElement0x10_68f530
template void EDataArray<EPoolElement0x10_68f530>::Dispose(); // 0x006909f0
template unsigned int EDataArray<EPoolElement0x10_68f530>::ElementNew(); // 0x00690a90
template void EDataArray<EPoolElement0x10_68f530>::ElementDelete(EPoolElement0x10_68f530 *element); // 0x00690c60
template void EDataArray<EPoolElement0x10_68f530>::ElementDeleteByID(unsigned int id); // 0x00690d10
template EPoolElement0x10_68f530 *EDataArray<EPoolElement0x10_68f530>::ElementGet(unsigned int id); // 0x00690d80
template EPoolElement0x10_68f530 *EDataArray<EPoolElement0x10_68f530>::ElementTryToGet(unsigned int id); // 0x00690d40

// EPoolElement0x28_68f600
template void EDataArray<EPoolElement0x28_68f600>::Dispose(); // 0x00690e80
template unsigned int EDataArray<EPoolElement0x28_68f600>::ElementNew(); // 0x00690f20
template void EDataArray<EPoolElement0x28_68f600>::ElementDelete(EPoolElement0x28_68f600 *element); // 0x006910f0
template void EDataArray<EPoolElement0x28_68f600>::ElementDeleteByID(unsigned int id); // 0x006911a0
template EPoolElement0x28_68f600 *EDataArray<EPoolElement0x28_68f600>::ElementGet(unsigned int id); // 0x00691210
template EPoolElement0x28_68f600 *EDataArray<EPoolElement0x28_68f600>::ElementTryToGet(unsigned int id); // 0x006911d0

// EPoolElement0x24_68fcd0
template void EDataArray<EPoolElement0x24_68fcd0>::Dispose(); // 0x00691310
template unsigned int EDataArray<EPoolElement0x24_68fcd0>::ElementNew(); // 0x006913b0
template void EDataArray<EPoolElement0x24_68fcd0>::ElementDelete(EPoolElement0x24_68fcd0 *element); // 0x00691580

// EPoolElement0x44
template EDataArray<EPoolElement0x44>::EDataArray(const char *name, int capacity, int flags, int category); // 0x00429810
template void EDataArray<EPoolElement0x44>::Dispose(); // 0x004298e0
template unsigned int EDataArray<EPoolElement0x44>::ElementNew(); // 0x00429980
template void EDataArray<EPoolElement0x44>::ElementDelete(EPoolElement0x44 *element); // 0x00429bb0
template void EDataArray<EPoolElement0x44>::ElementDeleteByID(unsigned int id); // 0x00429b50
template EPoolElement0x44 *EDataArray<EPoolElement0x44>::ElementGet(unsigned int id); // 0x00429b80
template EPoolElement0x44 *EDataArray<EPoolElement0x44>::ElementTryToGet(unsigned int id); // 0x00429c50

// EPoolElement0x48
template EDataArray<EPoolElement0x48>::EDataArray(const char *name, int capacity, int flags, int category); // 0x0047d9e0
template void EDataArray<EPoolElement0x48>::Dispose(); // 0x0047dab0
template unsigned int EDataArray<EPoolElement0x48>::ElementNew(); // 0x0047db50
template void EDataArray<EPoolElement0x48>::ElementDeleteAll(); // 0x0047dd20
template EPoolElement0x48 *EDataArray<EPoolElement0x48>::ElementGet(unsigned int id); // 0x0047ddc0
template EPoolElement0x48 *EDataArray<EPoolElement0x48>::ElementTryToGet(unsigned int id); // 0x0047df60
template void EDataArray<EPoolElement0x48>::SortIds(unsigned int *ids, int count, bool (*inOrder)(EPoolElement0x48 *, EPoolElement0x48 *)); // 0x0047ddf0
template bool EDataArray<EPoolElement0x48>::SetCapacity(int capacity, bool force); // 0x0047dfa0
template void EDataArray<EPoolElement0x48>::ResetCapacity(bool force); // 0x0047df30

// EPoolElement0x4c
template void EDataArray<EPoolElement0x4c>::Dispose(); // 0x0047f470
template unsigned int EDataArray<EPoolElement0x4c>::ElementNew(); // 0x0047f510
template void EDataArray<EPoolElement0x4c>::ElementDeleteAll(); // 0x0047f6e0
template EPoolElement0x4c *EDataArray<EPoolElement0x4c>::ElementGet(unsigned int id); // 0x0047f780
template EPoolElement0x4c *EDataArray<EPoolElement0x4c>::ElementTryToGet(unsigned int id); // 0x0047f920
template void EDataArray<EPoolElement0x4c>::SortIds(unsigned int *ids, int count, bool (*inOrder)(EPoolElement0x4c *, EPoolElement0x4c *)); // 0x0047f7b0

// EPoolElement0x50
template EDataArray<EPoolElement0x50>::EDataArray(const char *name, int capacity, int flags, int category); // 0x0048fae0
template unsigned int EDataArray<EPoolElement0x50>::ElementNew(); // 0x0048fbb0
template void EDataArray<EPoolElement0x50>::ElementDelete(EPoolElement0x50 *element); // 0x0048fd80
template EPoolElement0x50 *EDataArray<EPoolElement0x50>::ElementGet(unsigned int id); // 0x0048fe30
template EPoolElement0x50 *EDataArray<EPoolElement0x50>::ElementTryToGet(unsigned int id); // 0x0048fe60

// EPoolElement0x204
template EDataArray<EPoolElement0x204>::EDataArray(const char *name, int capacity, int flags, int category); // 0x0064a8f0
template void EDataArray<EPoolElement0x204>::Dispose(); // 0x0064a9c0
template unsigned int EDataArray<EPoolElement0x204>::ElementNew(); // 0x0064aa40
template void EDataArray<EPoolElement0x204>::ElementDeleteAll(); // 0x0064ac30
template EPoolElement0x204 *EDataArray<EPoolElement0x204>::ElementGet(unsigned int id); // 0x0064ad10
template EPoolElement0x204 *EDataArray<EPoolElement0x204>::ElementTryToGet(unsigned int id); // 0x0064acc0

// EPoolElement0x34_626ab0
template void EDataArray<EPoolElement0x34_626ab0>::Dispose(); // 0x00626a40
template unsigned int EDataArray<EPoolElement0x34_626ab0>::ElementNew(); // 0x00626ab0
template void EDataArray<EPoolElement0x34_626ab0>::ElementDelete(EPoolElement0x34_626ab0 *element); // 0x00626db0

// EPoolElement0x74
template EDataArray<EPoolElement0x74>::EDataArray(const char *name, int capacity, int flags, int category); // 0x004540c0
template void EDataArray<EPoolElement0x74>::Dispose(); // 0x00454190
template unsigned int EDataArray<EPoolElement0x74>::ElementNew(); // 0x00454220
template void EDataArray<EPoolElement0x74>::ElementDelete(EPoolElement0x74 *element); // 0x004543f0
template EPoolElement0x74 *EDataArray<EPoolElement0x74>::ElementGet(unsigned int id); // 0x00454490
template EPoolElement0x74 *EDataArray<EPoolElement0x74>::ElementTryToGet(unsigned int id); // 0x00454860
template void EDataArray<EPoolElement0x74>::SortIds(unsigned int *ids, int count, bool (*inOrder)(EPoolElement0x74 *, EPoolElement0x74 *)); // 0x004544c0

// EPoolElement0xc
template EDataArray<EPoolElement0xc>::EDataArray(const char *name, int capacity, int flags, int category); // 0x005d4a00
template void EDataArray<EPoolElement0xc>::Dispose(); // 0x005d4ad0
template unsigned int EDataArray<EPoolElement0xc>::ElementNew(); // 0x005d4b40
template void EDataArray<EPoolElement0xc>::ElementDelete(EPoolElement0xc *element); // 0x005d4dd0
template void EDataArray<EPoolElement0xc>::ElementDeleteByID(unsigned int id); // 0x005d4cf0
template EPoolElement0xc *EDataArray<EPoolElement0xc>::ElementGet(unsigned int id); // 0x005d4d20
template EPoolElement0xc *EDataArray<EPoolElement0xc>::ElementTryToGet(unsigned int id); // 0x005d4e60

void EResourceManager::SetTrapTextureString(const char *str) // 0x004829b0
{
    StrFree(m_trapTextureString);
    m_trapTextureString = 0;
    m_trapTextureString = StrDup(str, 0x1a);
}
