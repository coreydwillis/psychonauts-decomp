// Native synthetic harness exercising reconstructed engine C/C++ bodies
// without requiring the original game executable or assets (Issue #28).
//
// Compiles and links directly against:
//   - src/game/vector3.cpp (5 matched out-of-line Vector3 functions)
//   - src/game/engine.h (inline Vector3, EAABB, Clamp, Min, Max, IsNear helpers)
//   - src/game/file_memory.cpp (matched StrDup, CopyFileName, FreeFileName)
//   - src/game/resource_cache.cpp (matched ResourceCache hash/find/lookup/remove)
//   - src/game/resource_node.cpp (matched ResourceNode::SetOwner)
//   - src/game/script_state.cpp (matched EScriptObject::SetState & EScriptManager thread ops)
//   - src/lua/*.c (reconstructed Lua 4.0 runtime, 510 matched functions)

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "engine.h"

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

struct ResourceCacheEntry {
    char *m_name;
    void *m_value;
    unsigned int m_next;
};

unsigned int ResourceCacheHash(const unsigned char *name);

class ResourceCache {
public:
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

int main()
{
    test_vector3_reconstructed();
    test_lua40_reconstructed();
    test_resource_cache_reconstructed();
    test_resource_node_reconstructed();
    test_script_state_reconstructed();
    test_resource_array_reconstructed();

    if (g_failures != 0) {
        fprintf(stderr, "native_synthetic_harness: %d/%d checks failed\n", g_failures, g_checks);
        return 1;
    }
    printf("native_synthetic_harness: %d/%d checks passed\n", g_checks, g_checks);
    return 0;
}
