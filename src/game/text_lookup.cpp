// Looks up the texts of the game by their line codes.
#include <stdio.h>
#include <string.h>
#include "engine.h"
#include "classes.h"
#include "input_names.h"
#include "script_stack.h"

static char s_unknownText[0x104];   // 0x0078bd18, provisional name

// The texts of the level come before the ones that every level has.
const char *GameApp::FindText(const char *code) // 0x00504af0
{
    const char *text = 0;
    char path[0x104];
    _snprintf(path, sizeof(path), "StringTable.Level.%s", code);
    if (!m_scripts.GetString(m_gameScript->GetScriptObject(), path, &text)) {
        _snprintf(path, sizeof(path), "StringTable.Global.%s", code);
        if (!m_scripts.GetString(m_gameScript->GetScriptObject(), path, &text)) {
            _snprintf(s_unknownText, sizeof(s_unknownText), "Unknown Text String '/%s/'", code);
            return s_unknownText;
        }
    }
    return text;
}

// Replaces every line code between two slashes with its text, and then the names of the
// buttons. The result is only valid until the next call.
const char *GameApp::GetText(const char *id) // 0x00504bf0
{
    if (!id)
        return 0;
    unsigned int strLen = strlen(id);
    if (strLen == 0)
        return id;
    const char *p = id;
    char *d = m_text;
    const char *end = p + strLen;
    char *stop = &m_text[sizeof(m_text) - 1];
    int n = 0;
    int numFound = 0;
    char buffer[0x100];
    while (p < end) {
        if (*p == '/') {
            const char *close = strstr(p + 1, "/");
            if (!close) {
                // OB-023 (docs/original-bugs.md): neither copy of a single letter checks the space
                *d = *p;
                p++;
                d++;
                continue;
            }
            p++;
            unsigned int codeLen = close - p;
            // OB-022 (docs/original-bugs.md): a code of 256 letters leaves no space for the zero
            if (codeLen > sizeof(buffer))
                return id;
            if (codeLen) {
                memcpy(buffer, p, codeLen);
                buffer[codeLen] = 0;
                _strupr(buffer);
                const char *replacement = FindText(buffer);
                unsigned int numChars = strlen(replacement);
                if (d + numChars >= stop)
                    return id;
                memcpy(d, replacement, numChars);
                d += numChars;
            }
            p = close + 1;
            numFound++;
        } else {
            *d = *p;
            p++;
            d++;
        }
    }
    *d = 0;
    if (!numFound) {
        if (m_breakOnRawText) {
            char message[0xff];
            _snprintf(message, sizeof(message), "Raw string passed instead of Line Code\nOriginal String '%s'", id);
            message[sizeof(message) - 1] = 0;
            g_game->m_scripts.Break(message, 0);
        } else
            PrintScriptStack(g_game->GetScriptManager()->GetState(), 0, 0);
    }
    ReplaceInputNames(m_text);
    return m_text;
}

// If the input is on a gamepad, and there is one.
bool IsActiveGamepadInput(int input) // 0x00504f20
{
    return input >= FIRST_GAMEPAD_INPUT && input <= LAST_GAMEPAD_INPUT && IsGamepadInUse();
}
