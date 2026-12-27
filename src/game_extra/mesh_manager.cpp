// The mesh manager. Create and Destroy are in mesh.cpp. Method names are provisional,
// except PreloadMesh and DumpInfo, which are named after their script commands.
#include <string.h>
#include "mesh_manager.h"
#include "diagnostic.h"

EMeshManager::EMeshManager() : EMeshCache(0), m_pending(0, false) // 0x00454aa0
{
}

EMeshManager::~EMeshManager() // 0x00454ad0
{
    PurgeCache(true);
}

bool CreateMeshManager() // 0x00454b10
{
    if (!g_meshManager) {
        g_meshManager = new EMeshManager;
        return true;
    }
    return false;
}

void DestroyMeshManager() // 0x00454b60
{
    if (g_meshManager) {
        delete g_meshManager;
        g_meshManager = 0;
    }
}

// The key of a mesh in the cache: its full path in lower case.
void NormalizeMeshName(char *path, unsigned int size, const char *name) // 0x00454dc0
{
    strncpy(path, g_diagnosticFileFactory->GetFullPath(name, 9, 0, 0), size);
    path[size - 1] = 0;
    _strlwr(path);
}

bool EMeshManager::PreloadMesh(const char *name, int mode) // 0x00454e10
{
    char fullPath[0x104];
    NormalizeMeshName(fullPath, sizeof(fullPath), name);
    EMesh *mesh = (EMesh *)Find(fullPath, 0);
    if (mesh)
        return true;
    mesh = LoadMesh(fullPath, mode);
    if (mesh)
        UnloadMesh(mesh);
    return mesh != 0;
}

void EMeshManager::AddPending(MeshLifetimeView *mesh) // 0x00454f00
{
    m_pending.Add(mesh);
    mesh->SetPending();
}

// Deletes the meshes that nothing refers to and those that are never kept, or all of them.
void EMeshManager::PurgeCache(bool all) // 0x00455090
{
    EMeshCache::Iterator it(this);
    while (it.IsValid()) {
        MeshLifetimeView *mesh = it.GetValue();
        bool bPurge = false;
        if ((mesh->m_owner->m_keep != 0 && mesh->m_owner->m_keep != 1) || all)
            bPurge = true;
        if (mesh->m_owner->m_keep == 0 && mesh->GetReferences() == 0)
            bPurge = true;
        if (bPurge) {
            delete mesh;
            it.Remove();
        } else {
            it.Next();
        }
    }
    for (TArrayIterator<MeshLifetimeView *> pending(m_pending); pending.IsValid(); pending.Next())
        delete pending.Get();
    m_pending.SetCount(0, false);
}

// The release build only goes through the meshes.
void EMeshManager::DumpDebugInfo() // 0x004553f0
{
    for (EMeshCache::Iterator it(this); it.IsValid(); it.Next())
        MeshLifetimeView *mesh = it.GetValue();
}

void EMeshManager::GetBlendshapeMem(unsigned int *a, unsigned int *b) // 0x00455460
{
    *a = 0;
    *b = 0;
    for (EMeshCache::Iterator it(this); it.IsValid(); it.Next()) {
        MeshLifetimeView *mesh = it.GetValue();
        GetBlendshapeMem(mesh, a, b);
    }
}

// Does nothing in the release build.
void EMeshManager::GetBlendshapeMem(MeshLifetimeView *mesh, unsigned int *a, unsigned int *b) // 0x004554f0
{
}
