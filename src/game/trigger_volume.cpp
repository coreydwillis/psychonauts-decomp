// Volumes that tell scripts when something enters or leaves them. Function names are
// provisional.
#include "engine.h"
#include "trigger_volume.h"

void SendScriptMessage(EScriptObject *to, const char *msg, EScriptObject *from, int delay, const char *fmt, ...);

extern const char *g_enteredMessage;    // 0x0077eeb0, "EnteredTriggerVolume"
extern const char *g_exitedMessage;     // 0x0077eeb4, "ExitedTriggerVolume"

void ETriggerVolume::RemoveDeletedListeners() // 0x00485720
{
    for (TArrayIterator<EScriptObject *> it(m_listeners); it.IsValid(); it.Next()) {
        if (it.Get()->IsPendingKill()) {
            it.Remove();
            it.Previous();
        }
    }
}

bool ETriggerVolume::RemoveListener(EScriptObject *listener) // 0x00485980
{
    if (!listener)
        return false;
    for (TArrayIterator<EScriptObject *> it(m_listeners); it.IsValid(); it.Next()) {
        if (it.Get() == listener) {
            it.Remove();
            return true;
        }
    }
    return false;
}

void ETriggerVolume::RemoveEntity(EEntity *ent) // 0x00485c50
{
    RemoveEntity(ent, 0);
}

void ETriggerVolume::RemoveAllEntities() // 0x00485db0
{
    while (m_entities.GetCount())
        RemoveEntity(m_entities[0], 0);
}

void ETriggerVolume::AddEntity(EEntity *ent, Vector3 *position) // 0x00486200
{
    bool found = false;
    for (TArrayIterator<EEntity *> it(m_entities); it.IsValid(); it.Next()) {
        if (it.Get() == ent) {
            found = true;
            break;
        }
    }
    if (!found) {
        m_entities.Add(ent);
        Notify(g_enteredMessage, ent, position);
    }
}

void ETriggerVolume::RemoveDeleted() // 0x00486170
{
    RemoveDeletedListeners();
    for (TArrayIterator<EEntity *> it(m_entities); it.IsValid(); it.Next()) {
        if (it.Get()->IsDeleted()) {
            it.Remove();
            it.Previous();
        }
    }
}

void ETriggerVolume::RemoveEntity(EEntity *ent, Vector3 *position) // 0x004862d0
{
    bool found = false;
    for (TArrayIterator<EEntity *> it(m_entities); it.IsValid(); it.Next()) {
        if (it.Get() == ent) {
            it.Remove();
            found = true;
            break;
        }
    }
    if (found)
        Notify(g_exitedMessage, ent, position);
}

// Sends the message to every listener, with the name or the number of this volume.
void ETriggerVolume::Notify(const char *message, EEntity *ent, Vector3 *position) // 0x00486360
{
    const char *name = GetName();
    const char *format = position ? "SHfff" : "SH";
    if (!name) {
        name = (const char *)m_handle;
        format = position ? "HHfff" : "HH";
    }
    EScriptObject *sender = ent ? ent->GetScriptObject() : 0;
    for (TArrayIterator<EScriptObject *> it(m_listeners); it.IsValid(); it.Next()) {
        EScriptObject *listener = it.Get();
        if (position)
            SendScriptMessage(listener, message, sender, 0, format, name, GetHandle(), position->x, position->y, position->z);
        else
            SendScriptMessage(listener, message, sender, 0, format, name, GetHandle());
    }
}
