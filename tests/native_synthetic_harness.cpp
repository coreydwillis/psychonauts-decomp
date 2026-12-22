// Native synthetic harness exercising reconstructed engine C/C++ bodies
// without requiring the original game executable or assets (Issue #28).
//
// Compiles and links directly against:
//   - src/game/vector3.cpp (6 matched out-of-line Vector3 & EMatrix functions)
//   - src/game/color.cpp (matched Color::operator/=)
//   - src/game/engine.h (inline Vector3, EAABB, Clamp, Min, Max, IsNear helpers)
//   - src/game/diagnostic.cpp (matched NativeDiagnostic, DiagnosticSink, DiagnosticStream)
//   - src/game/file_manager.cpp (matched EFileManager::Open, AcquirePackedFile, PackedFileSlot)
//   - src/game/file_memory.cpp (matched StrDup, CopyFileName, FreeFileName)
//   - src/game/resource_array.cpp (matched SwapResourceArrays)
//   - src/game/resource_cache.cpp (matched ResourceCache hash/find/lookup/remove)
//   - src/game/resource_node.cpp (matched ResourceNode::SetOwner)
//   - src/game/buffered_file.cpp (matched EReadBufferedFile & EWriteBufferedFile)
//   - src/game/resource_stream.cpp (matched EStream, EFileReader & ResourceList)
//   - src/game/script_state.cpp (matched EScriptObject::SetState & EScriptManager thread ops)
//   - src/lua/*.c (reconstructed Lua 4.0 runtime, 510 matched functions)

#include <math.h>
#include <new>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "d3dx9_math_compat.h"
#include "diagnostic.h"
#include "engine.h"
#include "geometry.h"
#include "psycoop_hooks.h"

Color UnpackColor(unsigned int packed);

extern "C" {
#include "lauxlib.h"
#include "lualib.h"
}

static int g_checks = 0;
static int g_failures = 0;

static void check(bool cond, const char *expr, int line)
{
    g_checks++;
    if (!cond) {
        fprintf(stderr, "FAIL line %d: %s\n", line, expr);
        g_failures++;
    }
}

#define CHECK(expr) check((expr), #expr, __LINE__)

static bool nearf(float a, float b, float eps = 1e-5f)
{
    return fabsf(a - b) <= eps;
}

static void test_vector3_reconstructed()
{
    // operator+= and operator-= (src/game/vector3.cpp)
    Vector3 a(1.5f, -2.0f, 4.25f);
    Vector3 b(-0.5f, 3.0f, 0.75f);
    Vector3 &refAdd = (a += b);
    CHECK(&refAdd == &a);
    CHECK(nearf(a.x, 1.0f) && nearf(a.y, 1.0f) && nearf(a.z, 5.0f));

    Vector3 &refSub = (a -= b);
    CHECK(&refSub == &a);
    CHECK(nearf(a.x, 1.5f) && nearf(a.y, -2.0f) && nearf(a.z, 4.25f));

    // Cross product (src/game/vector3.cpp)
    Vector3 ex(1.0f, 0.0f, 0.0f);
    Vector3 ey(0.0f, 1.0f, 0.0f);
    Vector3 ez = ex.Cross(ey);
    CHECK(nearf(ez.x, 0.0f) && nearf(ez.y, 0.0f) && nearf(ez.z, 1.0f));

    Vector3 negEz = ey.Cross(ex);
    CHECK(nearf(negEz.x, 0.0f) && nearf(negEz.y, 0.0f) && nearf(negEz.z, -1.0f));

    Vector3 p(2.0f, -3.0f, 5.0f);
    Vector3 q(-4.0f, 6.0f, -10.0f); // parallel to p
    Vector3 pq = p.Cross(q);
    CHECK(nearf(pq.x, 0.0f) && nearf(pq.y, 0.0f) && nearf(pq.z, 0.0f));

    // Scalar * Vector3 (src/game/vector3.cpp)
    Vector3 scaled = -2.5f * Vector3(2.0f, -4.0f, 0.0f);
    CHECK(nearf(scaled.x, -5.0f) && nearf(scaled.y, 10.0f) && nearf(scaled.z, 0.0f));
    CHECK(signbit(scaled.z) != 0); // -2.5f * +0.0f preserves IEEE-754 -0.0f

    // DistanceSq (src/game/vector3.cpp)
    Vector3 d0(1.0f, 2.0f, 3.0f);
    Vector3 d1(4.0f, 6.0f, 3.0f);
    CHECK(nearf(DistanceSq(d0, d1), 25.0f));
    CHECK(nearf(DistanceSq(d1, d0), 25.0f));
    CHECK(nearf(DistanceSq(d0, d0), 0.0f));

    // Inline engine.h helpers: Length, Normalize, EAABB, Clamp, Min, Max
    Vector3 v345(3.0f, 4.0f, 0.0f);
    CHECK(nearf(v345.Length(), 5.0f));
    float origLen = v345.Normalize();
    CHECK(nearf(origLen, 5.0f));
    CHECK(nearf(v345.x, 0.6f) && nearf(v345.y, 0.8f) && nearf(v345.z, 0.0f));

    // Near-unit vector fast path returns 1.0f
    CHECK(nearf(v345.Normalize(), 1.0f));

    // Near-zero vector returns 0.0f without NaN
    Vector3 tiny(1e-7f, 0.0f, 0.0f);
    CHECK(nearf(tiny.Normalize(), 0.0f));
    CHECK(!isnan(tiny.x) && !isnan(tiny.y) && !isnan(tiny.z));

    EAABB box;
    box.min = Vector3(-2.0f, 0.0f, 4.0f);
    box.max = Vector3(6.0f, 10.0f, 8.0f);
    Vector3 center = box.GetCenter();
    Vector3 extent = box.GetExtent();
    CHECK(nearf(center.x, 2.0f) && nearf(center.y, 5.0f) && nearf(center.z, 6.0f));
    CHECK(nearf(extent.x, 4.0f) && nearf(extent.y, 5.0f) && nearf(extent.z, 2.0f));

    CHECK(Clamp(15, 0, 10) == 10);
    CHECK(Clamp(-3, 0, 10) == 0);
    CHECK(Clamp(7, 0, 10) == 7);
    CHECK(nearf(Clamp(2.5f, -1.0f, 1.0f), 1.0f));
    CHECK(nearf(Min(3.0f, -2.0f), -2.0f));
    CHECK(nearf(Max(3.0f, -2.0f), 3.0f));
    CHECK(IsNear(1.0f, 1.0f + 1e-6f, 1e-5f));

    // EMatrix::TransformVector (src/game/vector3.cpp) ignores translation row m[3]
    EMatrix mat;
    memset(&mat, 0, sizeof(mat));
    mat.m[0][0] = 0.0f;  mat.m[0][1] = 1.0f;  mat.m[0][2] = 0.0f;
    mat.m[1][0] = -1.0f; mat.m[1][1] = 0.0f;  mat.m[1][2] = 0.0f;
    mat.m[2][0] = 0.0f;  mat.m[2][1] = 0.0f;  mat.m[2][2] = 2.0f;
    mat.m[3][0] = 99.0f; mat.m[3][1] = 88.0f; mat.m[3][2] = 77.0f; // translation ignored
    Vector3 tv = mat.TransformVector(Vector3(3.0f, 4.0f, 5.0f));
    CHECK(nearf(tv.x, -4.0f) && nearf(tv.y, 3.0f) && nearf(tv.z, 10.0f));

    // Color::operator/= (src/game/color.cpp)
    Color c(2.0f, -4.0f, 6.0f, 0.0f);
    Color &refColor = (c /= -2.0f);
    CHECK(&refColor == &c);
    CHECK(nearf(c.r, -1.0f) && nearf(c.g, 2.0f) && nearf(c.b, -3.0f) && nearf(c.a, 0.0f));
    CHECK(signbit(c.a) != 0); // 0.0f * (1.0f / -2.0f) preserves -0.0f
}

static int synthetic_add_cb(lua_State *L)
{
    double a = lua_tonumber(L, 1);
    double b = lua_tonumber(L, 2);
    lua_pushnumber(L, a + b);
    return 1;
}

static void test_lua40_reconstructed()
{
    lua_State *L = lua_open(0);
    CHECK(L != NULL);
    if (!L)
        return;

    lua_baselibopen(L);
    lua_mathlibopen(L);
    lua_strlibopen(L);

    // Basic script evaluation, tables, and globals
    int rc = lua_dostring(L,
        "tbl = { a = 10, b = 32 }\n"
        "function sum_tbl(t) return t.a + t.b end\n"
        "result = sum_tbl(tbl)\n"
    );
    CHECK(rc == 0);
    lua_getglobal(L, "result");
    CHECK(lua_isnumber(L, -1) != 0);
    CHECK(nearf((float)lua_tonumber(L, -1), 42.0f));
    lua_pop(L, 1);

    // C function registration and invocation from Lua 4.0
    lua_register(L, "synthetic_add", synthetic_add_cb);
    // A call above slot 31 needs an extended argument in the 16-bit Lua VM.
    rc = lua_dostring(L,
        "do local a,b,c,d,e,f,g,h,i,j,k,l,m,n,o,p,q,r,s,t,u,v,w,x,y,z,aa,ab,ac,ad,ae,af "
        "extended_call = synthetic_add(20, 22) end");
    CHECK(rc == 0);
    lua_getglobal(L, "extended_call");
    CHECK(lua_isnumber(L, -1) && lua_tonumber(L, -1) == 42);
    lua_pop(L, 1);
    rc = lua_dostring(L, "cb_result = synthetic_add(19, 23)");
    CHECK(rc == 0);
    lua_getglobal(L, "cb_result");
    CHECK(nearf((float)lua_tonumber(L, -1), 42.0f));
    lua_pop(L, 1);

    // String library sanity
    rc = lua_dostring(L, "str_len = strlen('psychonauts')");
    CHECK(rc == 0);
    lua_getglobal(L, "str_len");
    CHECK(nearf((float)lua_tonumber(L, -1), 11.0f));
    lua_pop(L, 1);

    // Error paths return non-zero without crashing and leave VM usable
    int syntax_rc = lua_dostring(L, "function broken( end");
    CHECK(syntax_rc != 0);

    int runtime_rc = lua_dostring(L, "error('synthetic runtime failure')");
    CHECK(runtime_rc != 0);

    rc = lua_dostring(L, "after_err = 99");
    CHECK(rc == 0);
    lua_getglobal(L, "after_err");
    CHECK(nearf((float)lua_tonumber(L, -1), 99.0f));
    lua_pop(L, 1);

    lua_close(L);
}

// Forward declarations matching src/game/file_memory.cpp and src/game/resource_cache.cpp
char *StrDup(const char *s, int category);
char *CopyFileName(const char *s, int category);
void FreeFileName(char *block, int category, int flags);

struct ResourceCacheHandle {
    union {
        unsigned int m_raw;
        struct {
            unsigned int m_index : 31;
            unsigned int m_flag : 1;
        };
    };
};

class ResourceCache;

struct ResourceCacheEntry {
    void *operator new(size_t size, ResourceCache *cache, unsigned int *handle);
    char *m_name;
    void *m_value;
    unsigned int m_next;
};

unsigned int ResourceCacheHash(const unsigned char *name);

class ResourceCache {
public:
    ResourceCache() {}
    ResourceCache(int category);
    void *Insert(const char *name, void *value);
    unsigned int Rehash(unsigned int bucketCount);
    ResourceCacheHandle *Find(const char *name, unsigned int *bucket);
    void *Lookup(const char *name, void *fallback);
    bool TryGet(const char *name, void **output);
    void *Remove(const char *name, void *fallback);
    void Unlink(unsigned int handle, unsigned int bucket);

    unsigned int m_category : 5;
    unsigned int m_count : 27;
    unsigned int m_storageFlag : 1;
    unsigned int m_capacity : 31;
    ResourceCacheEntry *m_entries;
    unsigned int m_live;
    unsigned int m_freeHead;
    unsigned short m_generation;
    ResourceCacheHandle *m_buckets;
    unsigned int m_bucketCount;
};

// Storage for the reference constants that resource_cache.cpp keeps external.
extern const unsigned int g_resourceCachePrimes[12] = {
    17, 43, 101, 251, 601, 1201, 2503, 5003, 10007, 20011, 40009, 80021
};
extern const double g_resourceCacheLoadFactor = 1.25;

// Synthetic stand-in for the unreconstructed sparse-entry allocator (0x006a69c0):
// reuse the free list first, otherwise append within the caller-provided capacity.
void *ResourceCacheEntry::operator new(size_t, ResourceCache *cache, unsigned int *handle)
{
    unsigned int index;
    if (cache->m_freeHead == 0x7fffffffu) {
        if (cache->m_count >= cache->m_capacity)
            return NULL;
        index = cache->m_count;
        cache->m_count = cache->m_count + 1;
    } else {
        index = cache->m_freeHead;
        cache->m_freeHead = (*(unsigned int *)&cache->m_entries[index] >> 1) & 0x7fffffffu;
    }
    ResourceCacheEntry *entry = &cache->m_entries[index];
    unsigned short generation = cache->m_generation++;
    *(unsigned int *)entry = (generation & 0x7fffffffu) << 1;
    ++cache->m_live;
    *handle = index & 0x7fffffffu;
    return entry;
}

static void test_resource_cache_insert_rehash()
{
    // Constructor initializes only the sparse storage; buckets come from Rehash.
    ResourceCache cache(0x1a);
    CHECK(cache.m_category == 0x1au);
    CHECK(cache.m_count == 0u && cache.m_capacity == 0u && cache.m_storageFlag == 0u);
    CHECK(cache.m_entries == NULL && cache.m_live == 0u);
    CHECK(cache.m_freeHead == 0x7fffffffu && cache.m_generation == 0u);

    ResourceCacheEntry entries[32];
    memset(entries, 0, sizeof(entries));
    cache.m_entries = entries;
    cache.m_capacity = 32;
    cache.m_buckets = NULL;
    cache.m_bucketCount = 0;

    // Rehash(0) on an empty cache picks the first prime above the live count.
    CHECK(cache.Rehash(0) == 17u);
    CHECK(cache.m_bucketCount == 17u);
    for (unsigned int i = 0; i < 17; ++i)
        CHECK(cache.m_buckets[i].m_raw == 0xffffffffu);
    // Asking for the current size changes nothing.
    ResourceCacheHandle *before = cache.m_buckets;
    CHECK(cache.Rehash(17) == 17u);
    CHECK(cache.m_buckets == before);

    // Missing key inserts and returns 0; duplicate key overwrites and returns the old value.
    static int values[24];
    char names[24][16];
    int fallback = -1;
    for (int i = 0; i < 21; ++i) {
        snprintf(names[i], sizeof(names[i]), "res/%02d.plb", i);
        CHECK(cache.Insert(names[i], &values[i]) == NULL);
    }
    CHECK(cache.m_live == 21u);
    CHECK(cache.m_bucketCount == 17u); // 21 is not above 17 * 1.25 truncated
    int replacement = 7;
    CHECK(cache.Insert("res/03.plb", &replacement) == &values[3]);
    CHECK(cache.Lookup("res/03.plb", &fallback) == &replacement);
    CHECK(cache.m_live == 21u);

    // The 22nd live entry exceeds the load factor and rehashes to the next prime.
    snprintf(names[21], sizeof(names[21]), "res/%02d.plb", 21);
    CHECK(cache.Insert(names[21], &values[21]) == NULL);
    CHECK(cache.m_live == 22u);
    CHECK(cache.m_bucketCount == 43u);
    for (int i = 0; i < 22; ++i) {
        void *expected = i == 3 ? (void *)&replacement : (void *)&values[i];
        CHECK(cache.Lookup(names[i], &fallback) == expected);
    }
    CHECK(cache.Lookup("res/missing.plb", &fallback) == &fallback);

    // Removing frees the key and recycles the slot through the free list.
    CHECK(cache.Remove("res/05.plb", &fallback) == &values[5]);
    CHECK(cache.m_live == 21u);
    CHECK(cache.Insert("res/new.plb", &values[22]) == NULL);
    CHECK(cache.m_freeHead == 0x7fffffffu);
    CHECK(cache.Lookup("res/new.plb", &fallback) == &values[22]);

    for (unsigned int b = 0; b < cache.m_bucketCount; ++b) {
        unsigned int link = cache.m_buckets[b].m_raw;
        while (link != 0xffffffffu) {
            ResourceCacheEntry *entry = &entries[link & 0x7fffffffu];
            link = entry->m_next;
            FreeFileName(entry->m_name, 0x1a, 0);
        }
    }
    // Buckets come from Rehash's aligned allocation.
#ifdef _MSC_VER
    _aligned_free(cache.m_buckets);
#else
    free(cache.m_buckets);
#endif
}

static void test_resource_cache_reconstructed()
{
    // Verify hash determinism and collision-chain traversal across synthetic buckets
    unsigned int hEmpty = ResourceCacheHash((const unsigned char *)"");
    CHECK(hEmpty == 0u);
    unsigned int hMesh = ResourceCacheHash((const unsigned char *)"levels/ca/raz.plb");
    CHECK(hMesh != 0u);

    // Build a 1-bucket cache so all synthetic entries share a single collision chain.
    // Use real CopyFileName from src/game/file_memory.cpp so Remove() exercises FreeFileName().
    CHECK(StrDup(NULL, 0) == NULL);
    char *key0 = CopyFileName("mesh/a.plb", 0x1a);
    char *key1 = CopyFileName("mesh/b.plb", 0x1a);
    CHECK(key0 != NULL && strcmp(key0, "mesh/a.plb") == 0);
    CHECK(key1 != NULL && strcmp(key1, "mesh/b.plb") == 0);

    ResourceCacheHandle buckets[1];
    buckets[0].m_raw = 0u; // head -> entry 0

    int val0 = 101;
    int val1 = 202;
    int fallback = -1;

    ResourceCacheEntry entries[2];
    entries[0].m_name = key0;
    entries[0].m_value = &val0;
    entries[0].m_next = 1u; // chain to entry 1
    entries[1].m_name = key1;
    entries[1].m_value = &val1;
    entries[1].m_next = 0xffffffffu; // end of chain

    ResourceCache cache;
    memset(&cache, 0, sizeof(cache));
    cache.m_count = 2;
    cache.m_capacity = 2;
    cache.m_entries = entries;
    cache.m_live = 2;
    cache.m_freeHead = 0xffffffffu;
    cache.m_buckets = buckets;
    cache.m_bucketCount = 1;

    // Lookup hit (head and chained second entry) and missing key fallback
    CHECK(cache.Lookup("mesh/a.plb", &fallback) == &val0);
    CHECK(cache.Lookup("mesh/b.plb", &fallback) == &val1);
    CHECK(cache.Lookup("mesh/missing.plb", &fallback) == &fallback);

    // TryGet hit and miss
    void *out = NULL;
    CHECK(cache.TryGet("mesh/b.plb", &out) == true);
    CHECK(out == &val1);
    out = &fallback;
    CHECK(cache.TryGet("mesh/missing.plb", &out) == false);
    CHECK(out == &fallback);

    // Remove chained entry and verify free-list update (real FreeFileName frees key1)
    void *removed = cache.Remove("mesh/b.plb", &fallback);
    CHECK(removed == &val1);
    CHECK(cache.m_live == 1u);
    CHECK(cache.m_freeHead == 1u);
    CHECK(cache.Lookup("mesh/b.plb", &fallback) == &fallback);
    CHECK(cache.Lookup("mesh/a.plb", &fallback) == &val0);

    // Removing an already-removed key returns fallback
    CHECK(cache.Remove("mesh/b.plb", &fallback) == &fallback);

    // Clean up remaining allocated key0 via real FreeFileName
    FreeFileName(key0, 0x1a, 0);
}

struct ResourceLink {
    char pad0[8];
    void *m_owner;
    unsigned int m_index : 8;
    unsigned int m_otherFlags : 24;
    char pad10[0x1c];
};

class ResourceNode {
public:
    void SetOwner(void *owner);

    char pad0[0x4c];
    TArray<ResourceNode> m_children;
    TArray<ResourceLink> m_links;
    void *m_owner;
    char pad68[0x18];
};

static void test_resource_node_reconstructed()
{
    // Use raw aligned storage so TArray's non-default ctor and free()-calling dtor
    // do not run on stack-allocated synthetic fixture arrays.
    alignas(16) unsigned char rootBuf[sizeof(ResourceNode)];
    alignas(16) unsigned char childrenBuf[sizeof(ResourceNode) * 2];
    ResourceLink child0Links[2];
    ResourceLink child1Links[1];
    memset(rootBuf, 0, sizeof(rootBuf));
    memset(childrenBuf, 0, sizeof(childrenBuf));
    memset(child0Links, 0, sizeof(child0Links));
    memset(child1Links, 0, sizeof(child1Links));

    ResourceNode *root = (ResourceNode *)rootBuf;
    ResourceNode *children = (ResourceNode *)childrenBuf;

    root->m_children.m_data = children;
    root->m_children.m_count = 2;
    root->m_children.m_capacity = 2;

    children[0].m_links.m_data = child0Links;
    children[0].m_links.m_count = 2;
    children[0].m_links.m_capacity = 2;

    children[1].m_links.m_data = child1Links;
    children[1].m_links.m_count = 1;
    children[1].m_links.m_capacity = 1;

    int ownerToken = 777;
    root->SetOwner(&ownerToken);

    CHECK(root->m_owner == &ownerToken);
    CHECK(children[0].m_owner == &ownerToken);
    CHECK(children[1].m_owner == &ownerToken);
    CHECK(child0Links[0].m_owner == &ownerToken && child0Links[0].m_index == 0u);
    CHECK(child0Links[1].m_owner == &ownerToken && child0Links[1].m_index == 0u);
    CHECK(child1Links[0].m_owner == &ownerToken && child1Links[0].m_index == 1u);
}

// Storage for g_game used by GetScriptManager() in src/game/script_state.cpp
GameApp *g_game = NULL;

struct EScriptThread {
    void Reset();
    char unknown00[0x40];
    lua_State *m_L;
    char unknown44[0x4c - 0x44];
    int m_status;
    char unknown50[0x58 - 0x50];
    unsigned int m_field58;
};

static EScriptObject *g_active_so = NULL;

static int synthetic_set_state_cb(lua_State *L)
{
    g_active_so->SetState(L);
    return 0;
}

static void test_script_state_reconstructed()
{
    alignas(16) static unsigned char gameBuf[sizeof(GameApp)];
    memset(gameBuf, 0, sizeof(gameBuf));
    g_game = (GameApp *)gameBuf;

    EScriptManager *mgr = GetScriptManager();
    CHECK(mgr->GetThread(0) == NULL);

    lua_State *L = lua_open(0);
    lua_State *threadL = lua_open(0);
    CHECK(L != NULL && threadL != NULL);
    if (!L || !threadL)
        return;

    EScriptThread thread;
    memset(&thread, 0, sizeof(thread));
    thread.m_L = threadL;
    thread.m_status = 2; // non-4 active status
    thread.m_field58 = 0x1234u;
    lua_pushnumber(threadL, 7.0); // non-empty stack on threadL

    mgr->m_threads[2] = &thread;
    mgr->m_threadUsed[0] = (1u << 2);
    CHECK(mgr->GetThread(3) == &thread);
    CHECK(mgr->ThreadIsUsed(2));

    EScriptObject so;
    memset(&so, 0, sizeof(so));
    so.m_threadIndex = 3;
    so.m_1c_2 = true;
    g_active_so = &so;

    lua_register(L, "SetState", synthetic_set_state_cb);

    // 1. Valid SetState(obj, fn) sets obj.CurrentState = fn, clears m_1c_2, preserves non-4 thread
    int rc = lua_dostring(L,
        "obj = {}\n"
        "function st_idle() return 1 end\n"
        "SetState(obj, st_idle)\n"
        "ok_fn = (obj.CurrentState == st_idle) and 1 or 0\n"
    );
    CHECK(rc == 0);
    lua_getglobal(L, "ok_fn");
    CHECK(nearf((float)lua_tonumber(L, -1), 1.0f));
    lua_pop(L, 1);
    CHECK(so.m_1c_2 == false);
    CHECK(so.m_threadIndex == 3);
    CHECK(mgr->ThreadIsUsed(2));

    // 2. Valid SetState(obj, nil) with status == 4 resets and releases the thread
    thread.m_status = 4;
    rc = lua_dostring(L,
        "SetState(obj, nil)\n"
        "ok_nil = (obj.CurrentState == nil) and 1 or 0\n"
    );
    CHECK(rc == 0);
    lua_getglobal(L, "ok_nil");
    CHECK(nearf((float)lua_tonumber(L, -1), 1.0f));
    lua_pop(L, 1);
    CHECK(so.m_1c_2 == true);
    CHECK(so.m_threadIndex == 0);
    CHECK(thread.m_status == 0);
    CHECK(thread.m_field58 == 0u);
    CHECK(threadL->top == threadL->stack);
    CHECK(!mgr->ThreadIsUsed(2));

    // 3. Invalid argument calls trigger real Lua 4.0 lua_error and return non-zero
    CHECK(lua_dostring(L, "SetState()") != 0);
    CHECK(lua_dostring(L, "SetState(123, 456)") != 0);

    lua_close(threadL);
    lua_close(L);
    g_active_so = NULL;
    g_game = NULL;
}

void SwapResourceArrays(EArrayBase *first, EArrayBase *second);

static void test_resource_array_reconstructed()
{
    int bufA[2] = { 1, 2 };
    int bufB[3] = { 3, 4, 5 };
    EArrayBase a, b;
    memset(&a, 0, sizeof(a));
    memset(&b, 0, sizeof(b));
    a.m_category = 5;
    a.m_count = 2;
    a.m_flag = 1;
    a.m_capacity = 4;
    a.m_data = bufA;

    b.m_category = 12;
    b.m_count = 3;
    b.m_flag = 0;
    b.m_capacity = 8;
    b.m_data = bufB;

    SwapResourceArrays(&a, &b);

    CHECK(a.m_data == bufB && a.m_category == 12 && a.m_count == 3 && a.m_flag == 0 && a.m_capacity == 8);
    CHECK(b.m_data == bufA && b.m_category == 5 && b.m_count == 2 && b.m_flag == 1 && b.m_capacity == 4);
}

// External symbols required by src/game/buffered_file.cpp and src/game/resource_stream.cpp
EFileManager *g_diagnosticFileFactory = NULL;

void DiagnosticFile::Close() {}

class SyntheticMemFile : public DiagnosticFile {
public:
    SyntheticMemFile(const char *name, const unsigned char *initial, unsigned int len)
        : m_len(len), m_pos(0), m_closed(false)
    {
        m_name = (char *)name;
        memset(m_data, 0, sizeof(m_data));
        if (initial && len <= sizeof(m_data))
            memcpy(m_data, initial, len);
    }
    void Close() { m_closed = true; }
    unsigned int Read(void *data, unsigned int size)
    {
        if (m_pos >= m_len)
            return 0;
        unsigned int avail = m_len - m_pos;
        unsigned int n = size < avail ? size : avail;
        memcpy(data, m_data + m_pos, n);
        m_pos += n;
        return n;
    }
    unsigned int Write(const void *data, unsigned int size)
    {
        if (m_pos + size > sizeof(m_data))
            size = (unsigned int)sizeof(m_data) - m_pos;
        memcpy(m_data + m_pos, data, size);
        m_pos += size;
        if (m_pos > m_len)
            m_len = m_pos;
        return size;
    }
    unsigned int Seek(int offset, int origin)
    {
        int next = (origin == 0) ? offset : (origin == 2 ? (int)m_len + offset : (int)m_pos + offset);
        if (next < 0)
            next = 0;
        m_pos = (unsigned int)next;
        return m_pos;
    }
    unsigned int Size() { return m_len; }

    unsigned char m_data[512];
    unsigned int m_len;
    unsigned int m_pos;
    bool m_closed;
};

struct EReadBufferedFile : DiagnosticFile {
    EReadBufferedFile(DiagnosticFile *file, unsigned int capacity);
    ~EReadBufferedFile()
    {
        if (m_file)
            m_file->Close();
        if (m_buffer)
            _aligned_free(m_buffer);
        if (m_name)
            FreeFileName(m_name, 0x18, 1);
    }
    DiagnosticFile *m_file;
    void *m_buffer;
    unsigned int m_capacity;
    unsigned int m_valid;
    unsigned int m_position;

    unsigned int Read(void *data, unsigned int size);
    void Refill();
    unsigned int Size();
    unsigned int Write(const void *data, unsigned int size) { return 0; }
    unsigned int Seek(int offset, int origin) { return 0; }
    __int64 Vf18();
};

struct EWriteBufferedFile : DiagnosticFile {
    EWriteBufferedFile(DiagnosticFile *file, unsigned int capacity);
    ~EWriteBufferedFile()
    {
        Flush();
        if (m_file)
            m_file->Close();
        if (m_buffer)
            _aligned_free(m_buffer);
        if (m_name)
            FreeFileName(m_name, 0x18, 1);
    }
    DiagnosticFile *m_file;
    unsigned int m_capacity, m_pending, m_start;
    void *m_buffer;
    unsigned int Write(const void *data, unsigned int size);
    void Flush()
    {
        if (m_pending == 0)
            return;
        m_file->Write(m_buffer, m_pending);
        m_pending = 0;
        m_start = 0;
    }
    unsigned int Seek(int offset, int origin);
    unsigned int Read(void *data, unsigned int size);
    unsigned int Size();
    __int64 Vf18();
};

static void test_buffered_file_reconstructed()
{
    // Buffered reader: small buffered reads, refill, direct large bypass, and truncated EOF
    const char payload[] = "PSYCHONAUTS_SYNTHETIC_STREAM_0123456789";
    unsigned int payloadLen = (unsigned int)strlen(payload);
    SyntheticMemFile backing("synthetic.pkg", (const unsigned char *)payload, payloadLen);

    {
        EReadBufferedFile reader(&backing, 8);
        CHECK(reader.Size() == payloadLen);

        char out[64];
        memset(out, 0, sizeof(out));
        CHECK(reader.Read(out, 5) == 5u);
        CHECK(memcmp(out, "PSYCH", 5) == 0);

        // Second read crosses the 8-byte buffer boundary and triggers Refill()
        CHECK(reader.Read(out + 5, 6) == 6u);
        CHECK(memcmp(out, "PSYCHONAUTS", 11) == 0);

        // Large read (> capacity 8) drains remaining buffered bytes then bypasses buffer
        CHECK(reader.Read(out + 11, 18) == 18u);
        CHECK(memcmp(out, "PSYCHONAUTS_SYNTHETIC_STREAM_", 29) == 0);

        // Truncated read past EOF returns only remaining 10 bytes
        CHECK(reader.Read(out + 29, 32) == 10u);
        CHECK(memcmp(out, payload, payloadLen) == 0);
        CHECK(reader.Read(out, 4) == 0u);
    }
    CHECK(backing.m_closed == true);

    // Buffered writer: coalesces small writes, flushes on Seek/Size/large write
    SyntheticMemFile outBacking("out.pkg", NULL, 0);
    {
        EWriteBufferedFile writer(&outBacking, 8);
        CHECK(writer.Write("ABCD", 4) == 4u);
        CHECK(outBacking.m_len == 0u); // still buffered
        CHECK(writer.Write("EF", 2) == 2u);
        CHECK(outBacking.m_len == 0u); // still buffered
        CHECK(writer.Size() == 6u);    // Size() flushes pending bytes
        CHECK(outBacking.m_len == 6u);
        CHECK(writer.Write("0123456789", 10) == 10u); // >= capacity writes directly
        CHECK(outBacking.m_len == 16u);
    }
    CHECK(outBacking.m_closed == true);
    CHECK(memcmp(outBacking.m_data, "ABCDEF0123456789", 16) == 0);
}

// Forward declarations matching src/game/resource_stream.cpp
class EStream {
public:
    EStream() : m_flags(0), m_error(false) {}
    virtual ~EStream() {}
    void operator delete(void *block) { _aligned_free(block); }
    virtual const char *GetName() { return 0; }
    virtual void Read(void *data, unsigned int size) = 0;

    void ReadString(char *data, int capacity);
    void ReadString2b(char *data, int capacity);
    char *ReadAllocatedString(int category);

    unsigned int m_flags;
    unsigned int m_unknown8;
    bool m_error;
};

class EFileStream : public EStream {
public:
    EFileStream(DiagnosticFile *file, int mode) : m_file(file), m_owned(mode == 1) {}
    ~EFileStream();
    const char *GetName();

    DiagnosticFile *m_file;
    bool m_owned;
};

class EFileReader : public EFileStream {
public:
    EFileReader(DiagnosticFile *file, int mode) : EFileStream(file, mode) {}
    void Read(void *data, unsigned int size);
    void ReadBytes(void *data, unsigned int size);
};

class MeshResourceReader {
public:
    void *LoadFile(const char *name, int flags);
    void *ReadResource(EFileReader *reader, int flags);
};

void *MeshResourceReader::ReadResource(EFileReader *reader, int flags)
{
    (void)reader;
    (void)flags;
    return NULL;
}

// ResourceListPool, ResourceListNode and ResourceList come from engine.h

void ResourceList::Clear()
{
    m_count = 0;
    m_first = 0;
    m_last = 0;
    m_free = 0;
    if (m_pool) {
        m_pool->Release();
        m_pool = 0;
    }
}

static void test_resource_stream_reconstructed()
{
    // Construct a synthetic binary stream with:
    //   1. 4-byte length string "raz\0" (len=4)
    //   2. 2-byte length string "boyd\0" (len=5)
    //   3. 2-byte oversized string "overflow\0" (len=9, read with capacity=4 -> skipped & out[0]=0)
    //   4. 4-byte allocated string "camp\0" (len=5)
    unsigned char buf[64];
    unsigned int off = 0;
    auto put_u32 = [&](unsigned int v) {
        buf[off++] = (unsigned char)(v & 0xff);
        buf[off++] = (unsigned char)((v >> 8) & 0xff);
        buf[off++] = (unsigned char)((v >> 16) & 0xff);
        buf[off++] = (unsigned char)((v >> 24) & 0xff);
    };
    auto put_u16 = [&](unsigned short v) {
        buf[off++] = (unsigned char)(v & 0xff);
        buf[off++] = (unsigned char)((v >> 8) & 0xff);
    };
    auto put_str = [&](const char *s) {
        size_t n = strlen(s) + 1;
        memcpy(buf + off, s, n);
        off += (unsigned int)n;
    };

    put_u32(4); put_str("raz");
    put_u16(5); put_str("boyd");
    put_u16(9); put_str("overflow");
    put_u32(5); put_str("camp");

    SyntheticMemFile streamFile("scene.plb", buf, off);
    {
        EFileReader reader(&streamFile, 0);
        CHECK(strcmp(reader.GetName(), "scene.plb") == 0);

        char s1[16];
        reader.ReadString(s1, sizeof(s1));
        CHECK(strcmp(s1, "raz") == 0);
        CHECK(reader.m_error == false);

        char s2[16];
        reader.ReadString2b(s2, sizeof(s2));
        CHECK(strcmp(s2, "boyd") == 0);

        char s3[4] = { 'X', 'Y', 'Z', 0 };
        reader.ReadString2b(s3, sizeof(s3)); // len=9 >= capacity=4 -> skip + clear s3[0]
        CHECK(s3[0] == '\0');

        char *allocStr = reader.ReadAllocatedString(0x1a);
        CHECK(allocStr != NULL && strcmp(allocStr, "camp") == 0);
        MemFree(allocStr);

        // Reading past end marks m_error = true (truncated stream fixture)
        unsigned int tail = 0;
        reader.Read(&tail, 4);
        CHECK(reader.m_error == true);
    }
    CHECK(streamFile.m_closed == false); // mode=0 is non-owning

    // ResourceList doubly-linked pooled container operations
    ResourceList list;
    memset(&list, 0, sizeof(list));
    list.m_growth = 4;

    int a = 10, b = 20, c = 30, d = 40;
    ResourceListNode *na = list.PushBack(&a);
    list.PushBack(&c);
    list.InsertAfter(na, &b);
    list.PushFront(&d);
    CHECK(list.m_count == 4u);
    CHECK(list.GetFromBack(0)->m_data == &c);
    CHECK(list.GetFromBack(3)->m_data == &d);
    CHECK(list.GetFromBack(4) == NULL);
    CHECK(list.PopFront() == &d);
    CHECK(list.PopBack() == &c);
    CHECK(list.PopFront() == &a);
    CHECK(list.PopFront() == &b);
    CHECK(list.m_count == 0u);
    CHECK(list.m_pool == NULL); // ReleaseNode calls Clear() when count hits 0
}

// Forward declarations & test stubs matching src/game/file_manager.cpp
struct PackedFileSlot {
    char opaque0[8];
    void *m_first;
    void *m_second;
    unsigned int m_position;

    void Close();
    unsigned int Read(void *data, unsigned int size);
    unsigned int Seek(unsigned int offset, int origin);
    unsigned int Size();
};

struct PackageReadSource {
    char opaque0[0x20];
    DiagnosticFile *m_file;
};

struct PackageReadEntry {
    char opaque0[8];
    unsigned int m_offset;
    unsigned int m_size;
};

PackedFileSlot g_packedFileSlots[4];
DiagnosticFile *AcquirePackedFile(void *first, void *second);

static int g_last_resolve_mode = -1;
static void *g_resolve_first_out = NULL;
static void *g_resolve_second_out = NULL;
static const char *g_resolve_return = NULL;
static const char *g_last_native_open_name = NULL;
static unsigned int g_last_native_open_opts = 0;
static DiagnosticFile *g_native_open_result = NULL;

void EFileManager::Vf04(void *unknown) { (void)unknown; }
void EFileManager::Vf08() {}

const char *EFileManager::ResolvePath(const char *name, int mode, void **first, void **second)
{
    (void)name;
    g_last_resolve_mode = mode;
    *first = g_resolve_first_out;
    *second = g_resolve_second_out;
    return g_resolve_return;
}

DiagnosticFile *OpenNativeFile(const char *name, unsigned int options)
{
    g_last_native_open_name = name;
    g_last_native_open_opts = options;
    return g_native_open_result;
}

static void test_file_manager_reconstructed()
{
    memset(g_packedFileSlots, 0, sizeof(g_packedFileSlots));

    // 1. PackedFileSlot Read / Seek / Size / Close against a synthetic sub-slice
    const char rawPkg[] = "HEADER_SYNTH_SLICE_TRAILER";
    SyntheticMemFile pkgFile("data.pkg", (const unsigned char *)rawPkg, (unsigned int)strlen(rawPkg));

    PackageReadSource src;
    memset(&src, 0, sizeof(src));
    src.m_file = &pkgFile;

    PackageReadEntry entry;
    memset(&entry, 0, sizeof(entry));
    entry.m_offset = 7;  // "SYNTH_SLICE"
    entry.m_size = 11;

    PackedFileSlot *slot0 = (PackedFileSlot *)AcquirePackedFile(&src, &entry);
    CHECK(slot0 == &g_packedFileSlots[0]);
    CHECK(slot0->Size() == 11u);

    char out[16];
    memset(out, 0, sizeof(out));
    CHECK(slot0->Read(out, 5) == 5u);
    CHECK(memcmp(out, "SYNTH", 5) == 0);
    CHECK(slot0->Seek(1, 1) == 6u);      // skip '_'
    CHECK(slot0->Read(out, 20) == 5u);   // clamped to remaining 5 bytes ("SLICE")
    CHECK(memcmp(out, "SLICE", 5) == 0);
    CHECK(slot0->Seek(0, 0) == 0u);
    CHECK(slot0->Seek(3, 2) == 0xffffffffu); // unsupported origin preserves cursor
    CHECK(slot0->m_position == 0u);

    // 2. Pool exhaustion (4 slots) and slot reuse after Close()
    PackedFileSlot *slot1 = (PackedFileSlot *)AcquirePackedFile(&src, &entry);
    PackedFileSlot *slot2 = (PackedFileSlot *)AcquirePackedFile(&src, &entry);
    PackedFileSlot *slot3 = (PackedFileSlot *)AcquirePackedFile(&src, &entry);
    CHECK(slot1 == &g_packedFileSlots[1]);
    CHECK(slot2 == &g_packedFileSlots[2]);
    CHECK(slot3 == &g_packedFileSlots[3]);
    CHECK(AcquirePackedFile(&src, &entry) == NULL); // pool full

    slot1->Close();
    CHECK(slot1->m_first == NULL && slot1->m_second == NULL);
    CHECK((PackedFileSlot *)AcquirePackedFile(&src, &entry) == slot1); // reused

    // Clear pool for EFileManager::Open tests
    memset(g_packedFileSlots, 0, sizeof(g_packedFileSlots));

    // 3. EFileManager::Open validation, mode selection, packed dispatch, missing, and native fallback
    EFileManager mgr;
    memset(&mgr, 0, sizeof(mgr));
    // Re-install vtable via placement new
    new (&mgr) EFileManager();
    mgr.m_entryCount = 0;

    CHECK(mgr.Open(NULL, 0x400, 0) == NULL);
    CHECK(mgr.Open("a.plb", 0x0001, 0) == NULL); // bit outside 0x7f00 rejected

    // Empty packed array -> mode 9, missing resolver result -> NULL
    g_resolve_first_out = NULL;
    g_resolve_second_out = NULL;
    g_resolve_return = NULL;
    CHECK(mgr.Open("missing.plb", 0x400, 0) == NULL);
    CHECK(g_last_resolve_mode == 9);

    // Non-empty packed array + 0xb00 option bit -> mode 4, native fallback
    mgr.m_entryCount = 3;
    g_resolve_return = "resolved/native.plb";
    g_native_open_result = &pkgFile;
    CHECK(mgr.Open("native.plb", 0x200, 0) == &pkgFile);
    CHECK(g_last_resolve_mode == 4);
    CHECK(strcmp(g_last_native_open_name, "resolved/native.plb") == 0);
    CHECK(g_last_native_open_opts == 0x200u);

    // Non-empty packed array + non-0xb00 option -> mode 1, packed slot dispatch
    g_resolve_first_out = &src;
    g_resolve_second_out = &entry;
    g_resolve_return = NULL;
    DiagnosticFile *opened = mgr.Open("packed.plb", 0x400, 0);
    CHECK(opened == (DiagnosticFile *)&g_packedFileSlots[0]);
    CHECK(g_last_resolve_mode == 1);
}

static void test_diagnostic_reconstructed()
{
    // Wire g_diagnosticFileFactory -> EFileManager -> OpenNativeFile -> SyntheticMemFile
    EFileManager mgr;
    memset(&mgr, 0, sizeof(mgr));
    new (&mgr) EFileManager();
    mgr.m_entryCount = 1;
    g_diagnosticFileFactory = &mgr;

    SyntheticMemFile logFile("diag.log", NULL, 0);
    g_resolve_first_out = NULL;
    g_resolve_second_out = NULL;
    g_resolve_return = "diag.log";
    g_native_open_result = &logFile;

    DiagnosticSink sink;
    memset(&sink, 0, sizeof(sink));
    sink.m_stream.m_enabled = 0;
    sink.m_stream.m_name = "diag.log";
    g_diagnosticSink = &sink;

    // Disabled stream writes nothing
    NativeDiagnostic("ignored %d", 1);
    CHECK(logFile.m_len == 0u);

    // Enabled stream formats via VPrintf and appends message + newline through EFileManager::Open
    sink.m_stream.m_enabled = 1;
    NativeDiagnostic("level=%s id=%d", "CA", 42);
    CHECK(logFile.m_closed == true);
    CHECK(logFile.m_len == 15u);
    CHECK(memcmp(logFile.m_data, "level=CA id=42\n", 15) == 0);
    CHECK(g_last_native_open_opts == 0x800u);

    // Empty string is ignored even when enabled
    sink.Write("");
    CHECK(logFile.m_len == 15u);

    g_diagnosticSink = NULL;
    g_diagnosticFileFactory = NULL;
}

static void test_d3dx9_math_compat()
{
    // 1. Quaternion multiply (90 deg around Z composed with 90 deg around Z = 180 deg around Z)
    float s45 = sinf(3.14159265f * 0.25f);
    PsyQuat qz90 = { 0.0f, 0.0f, s45, s45 };
    PsyQuat qz180 = qz90;
    PsyD3DXQuaternionMultiply(&qz180, &qz180, &qz90); // in-place aliasing test
    CHECK(nearf(qz180.x, 0.0f) && nearf(qz180.y, 0.0f) && nearf(qz180.z, 1.0f) && nearf(qz180.w, 0.0f));

    // 2. Quaternion <-> Matrix round-trip + Vec4Transform
    PsyMat4 rot;
    PsyD3DXMatrixRotationQuaternion(&rot, &qz90);
    PsyVec4 vx = { 1.0f, 0.0f, 0.0f, 1.0f };
    PsyD3DXVec4Transform(&vx, &vx, &rot); // in-place aliasing test
    CHECK(nearf(vx.x, 0.0f) && nearf(vx.y, 1.0f) && nearf(vx.z, 0.0f) && nearf(vx.w, 1.0f));

    PsyQuat qBack;
    PsyD3DXQuaternionRotationMatrix(&qBack, &rot);
    float qDot = qBack.x * qz90.x + qBack.y * qz90.y + qBack.z * qz90.z + qBack.w * qz90.w;
    CHECK(nearf(fabsf(qDot), 1.0f));

    // 3. Matrix inverse (rotation + translation, in-place + determinant + singular check)
    PsyMat4 tr = rot;
    tr.m[3][0] = 3.0f; tr.m[3][1] = -4.0f; tr.m[3][2] = 5.0f;
    PsyMat4 inv;
    float det = 0.0f;
    CHECK(PsyD3DXMatrixInverse(&inv, &det, &tr) == &inv);
    CHECK(nearf(det, 1.0f));
    PsyVec4 pt = { 2.0f, -1.0f, 7.0f, 1.0f };
    PsyVec4 fwd, back;
    PsyD3DXVec4Transform(&fwd, &pt, &tr);
    PsyD3DXVec4Transform(&back, &fwd, &inv);
    CHECK(nearf(back.x, pt.x) && nearf(back.y, pt.y) && nearf(back.z, pt.z) && nearf(back.w, 1.0f));

    PsyMat4 zero;
    memset(&zero, 0, sizeof(zero));
    CHECK(PsyD3DXMatrixInverse(&inv, &det, &zero) == NULL);

    // 4. MatrixReflect across plane y = 2 (0x + 1y + 0z - 2 = 0): (1, 5, 3) -> (1, -1, 3)
    PsyPlane plane = { 0.0f, 2.0f, 0.0f, -4.0f }; // unnormalized on purpose
    PsyMat4 refl;
    PsyD3DXMatrixReflect(&refl, &plane);
    PsyVec4 pIn = { 1.0f, 5.0f, 3.0f, 1.0f };
    PsyVec4 pOut;
    PsyD3DXVec4Transform(&pOut, &pIn, &refl);
    CHECK(nearf(pOut.x, 1.0f) && nearf(pOut.y, -1.0f) && nearf(pOut.z, 3.0f) && nearf(pOut.w, 1.0f));

    // 5. MatrixLookAtRH: eye=(0,0,10), at=(0,0,0), up=(0,1,0) -> eye maps to (0,0,0), at to (0,0,-10)
    PsyVec3 eye = { 0.0f, 0.0f, 10.0f };
    PsyVec3 at  = { 0.0f, 0.0f, 0.0f };
    PsyVec3 up  = { 0.0f, 1.0f, 0.0f };
    PsyMat4 view;
    PsyD3DXMatrixLookAtRH(&view, &eye, &at, &up);
    PsyVec4 eyeV = { 0.0f, 0.0f, 10.0f, 1.0f };
    PsyVec4 atV  = { 0.0f, 0.0f, 0.0f, 1.0f };
    PsyD3DXVec4Transform(&eyeV, &eyeV, &view);
    PsyD3DXVec4Transform(&atV, &atV, &view);
    CHECK(nearf(eyeV.x, 0.0f) && nearf(eyeV.y, 0.0f) && nearf(eyeV.z, 0.0f));
    CHECK(nearf(atV.x, 0.0f) && nearf(atV.y, 0.0f) && nearf(atV.z, -10.0f));

    // 6. MatrixOrthoRH & MatrixPerspectiveFovRH map near (-zn) -> z=0 and far (-zf) -> z=1
    PsyMat4 ortho;
    PsyD3DXMatrixOrthoRH(&ortho, 20.0f, 10.0f, 1.0f, 101.0f);
    PsyVec4 oNear = { 0.0f, 0.0f, -1.0f, 1.0f };
    PsyVec4 oFar  = { 0.0f, 0.0f, -101.0f, 1.0f };
    PsyD3DXVec4Transform(&oNear, &oNear, &ortho);
    PsyD3DXVec4Transform(&oFar, &oFar, &ortho);
    CHECK(nearf(oNear.z, 0.0f) && nearf(oFar.z, 1.0f));

    PsyMat4 persp;
    PsyD3DXMatrixPerspectiveFovRH(&persp, 3.14159265f * 0.5f, 1.0f, 1.0f, 100.0f);
    PsyVec4 pNear = { 0.0f, 0.0f, -1.0f, 1.0f };
    PsyVec4 pFar  = { 0.0f, 0.0f, -100.0f, 1.0f };
    PsyD3DXVec4Transform(&pNear, &pNear, &persp);
    PsyD3DXVec4Transform(&pFar, &pFar, &persp);
    CHECK(nearf(pNear.z / pNear.w, 0.0f) && nearf(pFar.z / pFar.w, 1.0f));
}

static const char *g_last_hud_msg = NULL;
static void test_hud_cb(void *user_data, const char *message)
{
    (void)user_data;
    g_last_hud_msg = message;
}

static void test_psycoop_hooks_bridge()
{
    PsyCoopEngineHooks hooks;
    memset(&hooks, 0, sizeof(hooks));
    PsyCoopPopulateDecompHooks(&hooks, test_hud_cb, NULL);
    CHECK(hooks.is_complete() == true);

    // Before g_game is bound, get_global_lua_state returns NULL
    g_game = NULL;
    CHECK(hooks.get_global_lua_state(hooks.user_data) == NULL);

    alignas(16) static unsigned char coopGameBuf[sizeof(GameApp)];
    memset(coopGameBuf, 0, sizeof(coopGameBuf));
    g_game = (GameApp *)coopGameBuf;

    lua_State *L = lua_open(0);
    CHECK(L != NULL);
    if (!L) {
        g_game = NULL;
        return;
    }
    g_game->m_scripts.m_L = L;

    void *gotL = hooks.get_global_lua_state(hooks.user_data);
    CHECK(gotL == L);

    // Exercise exact DecompEngineAdapter read_global_float / read_global_string sequence
    CHECK(hooks.lua_dostring(gotL, "__psycoop_level = 'CABH'; __psycoop_px = 12.5") == 0);

    int top = hooks.lua_gettop(gotL);
    hooks.lua_getglobal(gotL, "__psycoop_px");
    CHECK(hooks.lua_type(gotL, -1) == 2); // kLuaTNumber == LUA_TNUMBER == 2
    CHECK(nearf(hooks.lua_tonumber(gotL, -1), 12.5f));
    hooks.lua_settop(gotL, top);
    CHECK(hooks.lua_gettop(gotL) == top);

    hooks.lua_getglobal(gotL, "__psycoop_level");
    CHECK(hooks.lua_type(gotL, -1) == 3); // kLuaTString == LUA_TSTRING == 3
    const char *lvl = hooks.lua_tostring(gotL, -1);
    CHECK(lvl != NULL && strcmp(lvl, "CABH") == 0);
    hooks.lua_settop(gotL, top);
    CHECK(hooks.lua_gettop(gotL) == top);

    g_last_hud_msg = NULL;
    hooks.on_hud_message(hooks.user_data, "Player 2 joined");
    CHECK(g_last_hud_msg != NULL && strcmp(g_last_hud_msg, "Player 2 joined") == 0);

    lua_close(L);
    g_game = NULL;
}

static void test_geometry_and_math_helpers()
{
    // SqrDistanceToTriangle & ETriangle helpers (src/game/triangle.cpp)
    ETriangle tri;
    tri.v0 = Vector3(0.0f, 0.0f, 0.0f);
    tri.v1 = Vector3(4.0f, 0.0f, 0.0f);
    tri.v2 = Vector3(0.0f, 4.0f, 0.0f);

    float s = -1.0f, t = -1.0f;
    // Point directly above the interior of the triangle
    float sqd = SqrDistanceToTriangle(Vector3(1.0f, 1.0f, 3.0f), tri, &s, &t);
    CHECK(nearf(sqd, 9.0f, 1e-4f));
    CHECK(nearf(s, 0.25f, 1e-4f) && nearf(t, 0.25f, 1e-4f));

    // Point closest to vertex v0
    sqd = SqrDistanceToTriangle(Vector3(-3.0f, -4.0f, 0.0f), tri, &s, &t);
    CHECK(nearf(sqd, 25.0f, 1e-4f));
    CHECK(nearf(s, 0.0f, 1e-4f) && nearf(t, 0.0f, 1e-4f));

    // Point closest to edge v0-v1 midpoint
    sqd = SqrDistanceToTriangle(Vector3(2.0f, -2.0f, 0.0f), tri, &s, &t);
    CHECK(nearf(sqd, 4.0f, 1e-4f));
    CHECK(nearf(s, 0.5f, 1e-4f) && nearf(t, 0.0f, 1e-4f));

    // ETriangle::GetPoint and CountSharedVertices
    Vector3 mid = tri.GetPoint(Vector2(0.25f, 0.25f));
    CHECK(nearf(mid.x, 1.0f) && nearf(mid.y, 1.0f) && nearf(mid.z, 0.0f));

    ETriangle shared;
    shared.v0 = Vector3(0.0f, 0.0f, 0.0f);
    shared.v1 = Vector3(4.0f, 0.0f, 0.0f);
    shared.v2 = Vector3(0.0f, -4.0f, 0.0f);
    CHECK(tri.CountSharedVertices(shared, 1e-3f) == 2);

    // ETriangle2::GetPoint & GetBarycentric (src/game/triangle.cpp)
    ETriangle2 tri2;
    tri2.v0 = Vector2(0.0f, 0.0f);
    tri2.v1 = Vector2(2.0f, 0.0f);
    tri2.v2 = Vector2(0.0f, 2.0f);
    Vector2 p2 = tri2.GetPoint(Vector2(0.25f, 0.5f));
    CHECK(nearf(p2.x, 0.5f) && nearf(p2.y, 1.0f));
    Vector2 uv2 = tri2.GetBarycentric(p2);
    CHECK(nearf(uv2.x, 0.25f, 1e-4f) && nearf(uv2.y, 0.5f, 1e-4f));

    // UnpackColor & EQuat::SetAxisAngle (src/game/math_helpers.cpp)
    Color packed = UnpackColor(0x80ff0080u);
    CHECK(nearf(packed.r, 1.0f, 1e-3f));
    CHECK(nearf(packed.g, 0.0f, 1e-3f));
    CHECK(nearf(packed.b, 128.0f / 255.0f, 1e-3f));
    CHECK(nearf(packed.a, 128.0f / 255.0f, 1e-3f));

    EQuat q;
    EAxisAngle aa;
    aa.axis = Vector3(0.0f, 1.0f, 0.0f);
    aa.angle = 90.0f;
    q.SetAxisAngle(aa);
    CHECK(nearf(q.x, 0.0f, 1e-4f) && nearf(q.y, 0.70710678f, 1e-4f) &&
          nearf(q.z, 0.0f, 1e-4f) && nearf(q.w, 0.70710678f, 1e-4f));
}

int main()
{
    test_vector3_reconstructed();
    test_geometry_and_math_helpers();
    test_lua40_reconstructed();
    test_resource_cache_reconstructed();
    test_resource_cache_insert_rehash();
    test_resource_node_reconstructed();
    test_script_state_reconstructed();
    test_resource_array_reconstructed();
    test_buffered_file_reconstructed();
    test_resource_stream_reconstructed();
    test_file_manager_reconstructed();
    test_diagnostic_reconstructed();
    test_d3dx9_math_compat();
    test_psycoop_hooks_bridge();

    if (g_failures != 0) {
        fprintf(stderr, "native_synthetic_harness: %d/%d checks failed\n", g_failures, g_checks);
        return 1;
    }
    printf("native_synthetic_harness: %d/%d checks passed\n", g_checks, g_checks);
    return 0;
}
