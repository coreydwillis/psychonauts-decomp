// Entities that are invisible for a limited time.
#include "engine.h"
#include "classes.h"
#include "invisibility.h"

void SendScriptMessage(EScriptObject *to, const char *msg, EScriptObject *from, int delay, const char *fmt, ...);

static const float INVISIBILITY_EPSILON = 0.00001f;

EInvisibilityEntity::EInvisibilityEntity(EDomain *domain, const char *name) : EEntity(domain, name) // 0x005e9870
{
    m_6c = 0;
    SetFlag(1, false);
    m_interestLevel = 0;
    m_list = new EDataArray<EInvisible>("Invisible List", 10, 0, 0);
}

EInvisibilityEntity::~EInvisibilityEntity() // 0x005e9950
{
    delete m_list;
}

// Makes the time run out after secs, or after the script's time if secs is negative.
// OB-013: crashes if the list is full. See docs/original-bugs.md.
void EInvisibilityEntity::RequestRender() // 0x005e9900
{
}

void EInvisibilityEntity::RunAffectors() // 0x005e9910
{
}

void EInvisibilityEntity::Init() // 0x005e99c0
{
    SetFlag(1, false);
}

void EInvisibilityEntity::AddEntity(void *entity, float secs) // 0x005e99e0
{
    if (secs < 0.0) {
        secs = 15.0f;
        g_game->GetScriptManager()->GetScriptTableValue(g_game->GetPlayerControl()->GetScriptObject(), "InvisibilityDuration", &secs);
    }
    bool bFound = false;
    EInvisible *element = 0;
    element = m_list->m_data;
    for (int i = 0; i <= m_list->m_lastIndex; i++, element++) {
        if (m_list->ElementIsUsed(element) && element->m_entity == entity) {
            bFound = true;
            if (secs < INVISIBILITY_EPSILON) {
                ((EMeshEntity *)element->m_entity)->SetIdealInvisibility(0.0f);
                m_list->ElementDelete(element);
                if (element->m_entity == (EEntity *)g_game->GetPlayerControl())
                    SendScriptMessage(g_game->GetPlayerControl()->GetScriptObject(), "InvisibilityEnded", 0, 0, 0);
            }
            break;
        }
    }
    if (!bFound) {
        unsigned int id = m_list->ElementNew();
        element = m_list->ElementGet(id);
    }
    element->m_entity = (EEntity *)entity;
    element->m_endTime = (float)g_game->GetTime() + secs;
}

// The player stays invisible for as long as it took since the last time.
void EInvisibilityEntity::HopThroughLasso() // 0x005ea0d0
{
    float lastActivation = 0.0f;
    float fDuration = 8.0f;
    float fCoolDown = 2.0f;
    float now = g_game->GetTime();
    EScriptObject *script = g_game->GetPlayerControl()->GetScriptObject();
    script->GetFloatField("lastInvisibilityActivation", &lastActivation);
    script->GetFloatField("InvisibilityDuration", &fDuration);
    script->GetFloatField("InvisibilityCoolDown", &fCoolDown);
    float time = g_game->GetTime() - lastActivation;
    if (time > fDuration)
        time = fDuration;
    g_game->GetPlayerControl()->GetScriptObject()->SetFloatField("lastInvisibilityActivation", g_game->GetTime() - (fDuration - time));
    float amount = ((EMeshEntity *)g_game->GetPlayerControl())->GetCurInvisibility();
    ((EMeshEntity *)g_game->GetPlayerControl())->SetIdealInvisibility(1.0f);
    m_hopTime = g_game->GetTime();
    AddEntity(g_game->GetPlayerControl(), time);
}

// Forgets the entities that have been deleted.
void EInvisibilityEntity::CleanupReferences() // 0x005ea390
{
    EEntity::Update();
    EInvisible *item = 0;
    item = m_list->m_data;
    for (int i = 0; i <= m_list->m_lastIndex; i++, item++) {
        if (m_list->ElementIsUsed(item) && item->m_entity->IsDeleted())
            m_list->ElementDelete(item);
    }
}

EInvisibilityEntity *NewInvisibilityEntity(EDomain *domain, const char *name) // 0x005ea870
{
    return new EInvisibilityEntity(domain, name);
}
