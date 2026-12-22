// Splits a text, such as a file name, at every separator. The name is made up.
#ifndef GAME_SPLIT_TEXT_H
#define GAME_SPLIT_TEXT_H

class ESplitText {
public:
    ESplitText(const char *text, char separator);   // 0x006a6b90
    ~ESplitText() {}
    const char *Get(int index);                     // 0x006a6c80

    char m_text[0x104];             // 0x00, with a 0 at the end of each part
    int m_count;                    // 0x104, the number of separators
    int m_starts[16];               // 0x108, of the parts after the first
};

#endif
