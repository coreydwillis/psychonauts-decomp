// Constructors and destructors of classes that own TArray members. Most owners are
// not identified yet: a class or element type is named by the address of one of its
// functions, and only the members these functions touch are known.
#include "classes.h"

// an element nothing is known of but its size
#define ARRAY_ITEM(name, size) struct EItem_##name { char m_bytes[size]; }
// Clear for elements with a destructor. Indexing m_data directly instead of through
// GetData() is what the original does for these.
#define ARRAY_CLEAR(type) \
    template <> void TArray<type>::Clear() \
    { \
        if (ArrayClearUsesElementLoop<type>::value) { \
            for (unsigned int i = 0; i < m_count; i++) \
                ((type *)m_data)[i].~type(); \
        } \
        Reserve(sizeof(type), 0); \
    }
// an element with a destructor; name is the address of the array's Clear or of the destructor
#define ARRAY_ITEM_DTOR(name, size) \
    struct EItem_##name { ~EItem_##name(); POOL_ELEMENT_DELETE char m_bytes[size]; }; \
    ARRAY_CLEAR(EItem_##name)

struct EZeroVec : public Vector3 {
    EZeroVec() { z = 0.0f; y = 0.0f; x = 0.0f; }
};

class ContextListBase {
public:
    ContextListBase(int mode);
    ~ContextListBase();
    char pad0[0x18];
};

ARRAY_ITEM_DTOR(407c20, 8)
ARRAY_ITEM_DTOR(407b00, 0x18)

struct EOwner_407c40 {
    EOwner_407c40();
    ~EOwner_407c40();
    TArray<EItem_407c20> m_0;       // 0x00
    void *m_buffer;                 // 0x0c, owned
    TArray<EItem_407b00> m_10;      // 0x10
    unsigned short m_1c;            // 0x1c
    unsigned short m_1e;            // 0x1e
};

EOwner_407c40::EOwner_407c40() // 0x00407c40
    : m_0(16, false), m_10(16, false)
{
    m_1c = 0xffff;
    m_1e = 0xffff;
}

EOwner_407c40::~EOwner_407c40() // 0x00407c90
{
    delete[] (EMemStorage *)m_buffer;
}

ARRAY_ITEM(4127a0, 0x10);
ARRAY_ITEM(412bf0, 0xc);

struct EOwner_418c30 {
    EOwner_418c30();
    ~EOwner_418c30();
    int m_0;                        // 0x00
    TArray<EItem_4127a0> m_4;       // 0x04
};

EOwner_418c30::EOwner_418c30() : m_0(0), m_4(0, false) // 0x00418c30
{
}

EOwner_418c30::~EOwner_418c30() // 0x00418c60
{
}

// kept in a list that starts at s_first
struct EOwner_40f060 {
    ~EOwner_40f060();
    char pad0[0xb4];
    TArray<EItem_4127a0> m_b4;      // 0xb4
    TArray<EItem_412bf0> m_c0;      // 0xc0
    EOwner_40f060 *m_next;          // 0xcc
    static EOwner_40f060 *s_first;  // 0x00782f7c
};

EOwner_40f060::~EOwner_40f060() // 0x0040f060
{
    EOwner_40f060 **link = &s_first;
    while (*link && *link != this)
        link = &(*link)->m_next;
    *link = (*link)->m_next;
}

ARRAY_ITEM(4226b0, 8);
void Unknown5ec670();
void Unknown5eba30();

struct EOwner_420370 {
    EOwner_420370();
    TArray<EItem_4226b0> m_0;       // 0x00
    unsigned short m_c;             // 0x0c
};

EOwner_420370::EOwner_420370() : m_0(6, false) // 0x00420370
{
    m_c = 0xffff;
    Unknown5ec670();
    Unknown5eba30();
}

ARRAY_ITEM(422650, 4);
ARRAY_ITEM(4228c0, 1);

struct EOwner_420ce0 {
    ~EOwner_420ce0();
    char pad0[0xb0];
    TArray<EItem_4228c0> m_b0;      // 0xb0
    TArray<Vector3> m_bc;           // 0xbc
    TArray<Vector3> m_c8;           // 0xc8
    TArray<Vector3> m_d4;           // 0xd4
    TArray<EItem_422650 *> m_e0;      // 0xe0
};

EOwner_420ce0::~EOwner_420ce0() // 0x00420ce0, not matched yet
{
}

// A hash map: the entry storage of a ResourceCache with its bucket table.
class EHashMap {
public:
    EHashMap(int category);         // 0x006a6100
    ~EHashMap();                    // 0x006a6140
    void Clear();                   // 0x006a6360
    char pad0[0x20];
};

ARRAY_ITEM(43b780, 4);

class EOwner_454aa0 : public EHashMap {
public:
    EOwner_454aa0();
    ~EOwner_454aa0();
    void Unknown455090(int a);
    TArray<EItem_43b780 *> m_20;      // 0x20
};

EOwner_454aa0::EOwner_454aa0() : EHashMap(0), m_20(0, false) // 0x00454aa0
{
}

EOwner_454aa0::~EOwner_454aa0() // 0x00454ad0
{
    Unknown455090(1);
}

ARRAY_ITEM(45a5b0, 4);

struct EOwner_45a1d0 {
    EOwner_45a1d0();
    char pad0[8];
    TArray<int> m_8;                // 0x08
    TArray<EItem_422650 *> m_14;      // 0x14
    TArray<unsigned int> m_20;      // 0x20
    void *m_buffer;                 // 0x2c
    TArray<int> m_30;               // 0x30
    TArray<EItem_45a5b0 *> m_3c;      // 0x3c
};

EOwner_45a1d0::EOwner_45a1d0() // 0x0045a1d0
    : m_8(10, false), m_14(10, false), m_20(10, false), m_buffer(0), m_30(0, false), m_3c(10, false)
{
}

ARRAY_ITEM(46dfe0, 4);

class EOwner_485550 {
public:
    EOwner_485550();
    virtual ~EOwner_485550();       // 0x00485660
    POOL_ELEMENT_DELETE
    char pad4[0x28 - 4];
};

class EOwner_485c20 : public EOwner_485550 {
public:
    EOwner_485c20();
    TArray<EItem_46dfe0 *> m_28;      // 0x28
};

EOwner_485c20::EOwner_485c20() : m_28(21, false) // 0x00485c20
{
}

struct EOwned_4865b0 {
    ~EOwned_4865b0();
    POOL_ELEMENT_DELETE
};

class EOwner_4867b0 : public EOwner_485550 {
public:
    ~EOwner_4867b0();
    TArray<EItem_46dfe0 *> m_28;      // 0x28
    char pad34[4];
    EOwned_4865b0 *m_38;            // 0x38
    char pad3c[0x80 - 0x3c];
    int m_80 : 1;                   // 0x80
    int m_ownsObject : 1;
};

EOwner_4867b0::~EOwner_4867b0() // 0x004867b0
{
    if (m_ownsObject)
        delete m_38;
}

ARRAY_ITEM(491690, 4);

struct EOwner_4914a0 {
    EOwner_4914a0();
    ~EOwner_4914a0();
    TArray<EItem_491690 *> m_items; // 0x00, owned
};

EOwner_4914a0::EOwner_4914a0() : m_items(10, false) // 0x004914a0
{
}

EOwner_4914a0::~EOwner_4914a0() // 0x004914c0
{
    for (unsigned int i = 0; i < m_items.m_count; i++)
        delete[] (EMemStorage *)m_items[i];
}

ARRAY_ITEM(4b5dc0, 0xc);

class EOwner_420960 {
public:
    EOwner_420960(int a, int b);
    virtual ~EOwner_420960();       // 0x00420b60
    POOL_ELEMENT_DELETE
    char pad4[0x6c - 4];
};

class EOwner_4b5af0 : public EOwner_420960 {
public:
    EOwner_4b5af0(int a, int b);
    TArray<EItem_4b5dc0> m_6c;      // 0x6c
};

EOwner_4b5af0::EOwner_4b5af0(int a, int b) : EOwner_420960(a, b), m_6c(12, false) // 0x004b5af0
{
}

ARRAY_ITEM(4f6a90, 0x10);

class EOwner_4e5d70 {
public:
    virtual ~EOwner_4e5d70();       // 0x004e5d70
    POOL_ELEMENT_DELETE
};

class EOwner_4f2f80 : public EOwner_4e5d70 {
public:
    ~EOwner_4f2f80();
    char pad4[0x2b8 - 4];
    TArray<EItem_4f6a90> m_2b8;     // 0x2b8
};

EOwner_4f2f80::~EOwner_4f2f80() // 0x004f2f80
{
}


ARRAY_ITEM(50ab50, 4);

struct EOwner_508af0 {
    ~EOwner_508af0();
    char pad0[0x38];
    TArray<EItem_50ab50 *> m_38;      // 0x38
    TArray<unsigned int> m_44;      // 0x44
};

EOwner_508af0::~EOwner_508af0() // 0x00508af0
{
}

ARRAY_ITEM(4b4cc0, 4);
ARRAY_ITEM(533230, 4);

struct EOwner_52d130 {
    ~EOwner_52d130();
    TArray<EItem_533230 *> m_0;       // 0x00
    TArray<EItem_4b4cc0 *> m_c;       // 0x0c
};

EOwner_52d130::~EOwner_52d130() // 0x0052d130, not matched yet
{
}

// an array of bytes, probably a string
struct EItem_485280 {
    TArray<char> m_0;               // 0x00
    POOL_ELEMENT_DELETE
};
ARRAY_CLEAR(EItem_485280)
struct EItem_5d9480 {
    TArray<EItem_485280> m_0;       // 0x00
    char padc[0x20 - 0xc];
    POOL_ELEMENT_DELETE
};
ARRAY_CLEAR(EItem_5d9480)

class EOwner_5d5260 : public EOwner_4e5d70 {
public:
    ~EOwner_5d5260();
    char pad4[0x230 - 4];
    TArray<EItem_5d9480> m_230;     // 0x230
    char pad23c[0x2b4 - 0x23c];
    TArray<unsigned int> m_2b4;     // 0x2b4
};

EOwner_5d5260::~EOwner_5d5260() // 0x005d5260, not matched yet
{
}

ARRAY_ITEM(5e1e70, 0x10c);
ARRAY_ITEM(5e1f40, 0x102);

struct EOwner_5dbf90 {
    ~EOwner_5dbf90();
    void Unknown5dbff0(int a);
    TArray<EItem_5e1e70> m_0;       // 0x00
    char padc[0x24 - 0xc];
    TArray<EItem_5e1f40> m_24;      // 0x24
    TArray<unsigned int> m_30;      // 0x30
    char pad3c[0xc8 - 0x3c];
    TArray<EItem_485280> m_c8;      // 0xc8
};

EOwner_5dbf90::~EOwner_5dbf90() // 0x005dbf90, not matched yet
{
    Unknown5dbff0(1);
}

class EOwner_43c2e0 {
public:
    EOwner_43c2e0(int a, int b);
    virtual ~EOwner_43c2e0();       // 0x0043c5d0
    POOL_ELEMENT_DELETE
    char pad4[0x110 - 4];
};

ARRAY_ITEM_DTOR(5e9530, 0x1c)

class EOwner_5e85a0 : public EOwner_43c2e0 {
public:
    EOwner_5e85a0(int a, int b);
    ~EOwner_5e85a0();
    void Unknown5e8980(int a);
    char pad110[8];
    EZeroVec m_118;                 // 0x118
    TArray<EItem_5e9530> m_124;     // 0x124
};

EOwner_5e85a0::EOwner_5e85a0(int a, int b) : EOwner_43c2e0(a, b), m_124(0, false) // 0x005e85a0
{
}

EOwner_5e85a0::~EOwner_5e85a0() // 0x005e8630
{
    Unknown5e8980(0);
}

ARRAY_ITEM(46e040, 4);

class EOwner_5eba40 : public EOwner_43c2e0 {
public:
    EOwner_5eba40(int a, int b);
    TArray<EItem_46e040 *> m_110;     // 0x110
};

EOwner_5eba40::EOwner_5eba40(int a, int b) : EOwner_43c2e0(a, b), m_110(0, false) // 0x005eba40
{
}

ARRAY_ITEM_DTOR(6263f0, 4)

struct EOwner_623e70 {
    EOwner_623e70();
    bool m_0;                       // 0x00
    float m_4;                      // 0x04
    bool m_8;                       // 0x08
    TArray<EItem_485280> m_c;       // 0x0c
    TArray<EItem_485280> m_18;      // 0x18
    char pad24[0x30 - 0x24];
    bool m_30, m_31, m_32;          // 0x30
    TArray<EItem_6263f0> m_34;      // 0x34
    char pad40[4];
    int m_44;                       // 0x44
    float m_48;                     // 0x48
    float m_4c;                     // 0x4c
    ~EOwner_623e70();
};

EOwner_623e70::EOwner_623e70() : m_c(0, false), m_18(0, false), m_34(0, false) // 0x00623e70
{
    m_8 = false;
    m_30 = true;
    m_0 = false;
    m_31 = false;
    m_32 = false;
    m_4 = 0.0f;
    m_48 = 0.0f;
    m_44 = 0;
    m_4c = 0.0f;
}

EOwner_623e70::~EOwner_623e70() // 0x00624110, not matched yet
{
    m_c.Clear();
    m_18.Clear();
    m_34.Clear();
}

ARRAY_ITEM(649ce0, 0x201);
ARRAY_ITEM(649c10, 0x208);

// its implicit destructor is 0x00649e90
struct EOwner_638a00 {
    EOwner_638a00();
    POOL_ELEMENT_DELETE
    char pad0[0xa];
    bool m_a;                       // 0x0a
    char padb[0x109 - 0xb];
    bool m_109;                     // 0x109
    char pad10a[0x208 - 0x10a];
    TArray<EItem_649c10> m_208;     // 0x208
    TArray<EItem_649c10> m_214;     // 0x214
    TArray<EItem_649ce0> m_220;     // 0x220
    int m_22c;                      // 0x22c
};

EOwner_638a00::EOwner_638a00() : m_208(15, false), m_214(15, false), m_220(15, false) // 0x00638a00
{
    m_a = false;
    m_109 = false;
    m_22c = 0;
}

ARRAY_CLEAR(EOwner_638a00)

class EOwnerBase_634f30 {
public:
    virtual void Unknown0() = 0;
};

class EOwner_637e00 : public EOwnerBase_634f30 {
public:
    EOwner_637e00();
    ~EOwner_637e00();
    virtual void Unknown0();
    char pad4[0x10 - 4];
    int m_10;                       // 0x10
    TArray<EItem_649ce0> m_14;      // 0x14
    TArray<EOwner_638a00> m_20;      // 0x20
    char pad2c[0x7c - 0x2c];
    int m_7c;                       // 0x7c
    char pad80[0x94 - 0x80];
    int m_94;                       // 0x94
    char pad98[0xa8 - 0x98];
    float m_a8;                     // 0xa8
};

EOwner_637e00::EOwner_637e00() : m_10(-1), m_14(15, false), m_20(15, false) // 0x00637e00
{
    m_7c = 0;
    m_94 = 0;
    m_a8 = 0.0f;
}

EOwner_637e00::~EOwner_637e00() // 0x00637dc0, not matched yet
{
}

struct EItem_649b20 {
    char pad0[0xc];
    TArray<char> m_c;               // 0x0c
    char pad18[0x30 - 0x18];
    POOL_ELEMENT_DELETE
};
ARRAY_CLEAR(EItem_649b20)

class EOwner_63eab0 {
public:
    virtual void Unknown0();
    ~EOwner_63eab0();
    char pad4[0x6c - 4];
    TArray<EItem_649b20> m_6c;      // 0x6c
};

EOwner_63eab0::~EOwner_63eab0() // 0x0063eab0
{
}

ARRAY_ITEM_DTOR(6499e0, 0x28)
ARRAY_ITEM_DTOR(6517e0, 0x6c)

struct EOwner_642370 {
    void ClearItems();
    char pad0[0x144];
    TArray<EItem_6499e0> m_144;     // 0x144
};

void EOwner_642370::ClearItems() // 0x00642370, not matched yet
{
    m_144.Clear();
}

struct EOwner_64f5b0 {
    void ClearItems();
    char pad0[0x438];
    TArray<EItem_6517e0> m_438;     // 0x438
};

void EOwner_64f5b0::ClearItems() // 0x0064f5b0, not matched yet
{
    m_438.Clear();
}

struct EOwner_64c6c0 {
    ~EOwner_64c6c0();
    char pad0[0x254];
    TArray<long> m_254;             // 0x254
};

EOwner_64c6c0::~EOwner_64c6c0() // 0x0064c6c0
{
}

struct EItem_536a40 {
    ~EItem_536a40() {}
    POOL_ELEMENT_DELETE
    char m_bytes[0x20];
};
ARRAY_CLEAR(EItem_536a40)

struct EOwner_653060 {
    ~EOwner_653060();
    void Unknown6541b0();
    char pad0[0xc];
    TArray<unsigned int> m_c;       // 0x0c
    char pad18[0x70 - 0x18];
    TArray<EItem_43b780 *> m_70;      // 0x70
    TArray<EItem_536a40> m_7c;      // 0x7c
    char pad88[0x190 - 0x88];
    ContextListBase m_190;          // 0x190
};

EOwner_653060::~EOwner_653060() // 0x00653060
{
    Unknown6541b0();
}

ARRAY_ITEM(6637c0, 0x100);

struct EOwner_6570d0 {
    ~EOwner_6570d0();
    char pad0[0x138];
    TArray<EItem_485280> m_138;     // 0x138
    TArray<EItem_6637c0> m_144;     // 0x144
    char pad150[0x270 - 0x150];
    ContextListBase m_270;          // 0x270
};

EOwner_6570d0::~EOwner_6570d0() // 0x006570d0, not matched yet
{
}

ARRAY_ITEM(6685f0, 0xc);
ARRAY_ITEM(66a660, 4);
ARRAY_ITEM_DTOR(679da0, 8)

class EOwner_677790 {
public:
    virtual ~EOwner_677790();       // 0x00677790
    POOL_ELEMENT_DELETE
};

class EOwner_6674d0 : public EOwner_677790 {
public:
    ~EOwner_6674d0();
    char pad4[0xb8 - 4];
    TArray<EItem_6685f0> m_b8;      // 0xb8
};

EOwner_6674d0::~EOwner_6674d0() // 0x006674d0
{
}

class EOwner_676860 {
public:
    virtual ~EOwner_676860();       // 0x00676860
    POOL_ELEMENT_DELETE
};

class EOwner_66a110 : public EOwner_676860 {
public:
    ~EOwner_66a110();
    char pad4[0x84 - 4];
    TArray<EItem_66a660 *> m_84;      // 0x84
    TArray<EItem_66a660 *> m_90;      // 0x90
};

EOwner_66a110::~EOwner_66a110() // 0x0066a110
{
}

class EOwner_678cd0 : public EOwner_676860 {
public:
    ~EOwner_678cd0();
    void ClearItems();
    char pad4[0x8c - 4];
    int m_8c;                       // 0x8c
    char pad90[4];
    TArray<EItem_679da0> m_94;      // 0x94
};

EOwner_678cd0::~EOwner_678cd0() // 0x00678cd0
{
    ClearItems();
}

void EOwner_678cd0::ClearItems() // 0x00679330
{
    m_94.Clear();
    m_8c = -1;
}
