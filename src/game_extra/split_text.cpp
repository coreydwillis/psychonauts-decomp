#include "engine.h"
#include "split_text.h"

ESplitText::ESplitText(const char *text, char separator) // 0x006a6b90
{
    int length = strlen(text);
    strcpy(m_text, text);
    m_count = 0;
    for (int i = 0; i < length; i++) {
        if (m_text[i] != separator)
            continue;
        m_text[i] = 0;
        m_starts[m_count] = i + 1;
        m_count++;
    }
}

const char *ESplitText::Get(int index) // 0x006a6c80
{
    return index ? m_text + m_starts[index - 1] : m_text;
}
