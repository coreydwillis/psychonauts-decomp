// Dialogue line queue queries reconstructed from the supported Steam PE32.
// Class layout names are provisional.
#include "engine.h"

bool ESaylineManager::IsDone(EScriptObject *speaker) // 0x005dd990
{
    for (int i = 0; i < 1; i++) {
        ESayline *line = m_lines[i];
        if (!line)
            continue;
        if (line->GetSpeaker() == speaker)
            return line->IsDone();
    }
    return true;
}

EScriptObject *ESaylineManager::GetSpeaker() // 0x005dcf40
{
    if (m_lines[0] && m_lines[0]->GetSpeaker() && !m_lines[0]->GetSpeaker()->IsPendingKill())
        return m_lines[0]->GetSpeaker();
    return 0;
}

// 0x005dbff0. Without all, only lines still playing are removed.
bool ESaylineManager::Remove(bool all)
{
    bool removed = false;
    if (m_lines[0] && (all || !m_lines[0]->IsFinished())) {
        removed = true;
        RemoveSpeaker(m_lines[0]->GetSpeaker());
    }
    if (m_lines[1] && (all || !m_lines[1]->IsFinished())) {
        RemoveSpeaker(m_lines[1]->GetSpeaker());
        removed = true;
    }
    return removed;
}
