// Fonts: loads them, measures text and draws it. Text can hold icons as /name/.
#include "font.h"
#include "classes.h"
#include "diagnostic.h"
#include "sprites.h"
#include "language_layout.h"
#include "estring.h"
#include "split_text.h"

// Two objects that hold a list each. What they are is not known yet.
struct EScreenList {
    char pad0[0x10];
    int m_count;                    // 0x10
};

struct EScreenList88d8 {
    bool IsActive() { return m_list->m_count > 0; }

    int m_0;
    EScreenList *m_list;            // 0x04
};

struct EScreenList88dc {
    bool IsActive() { return m_list->m_count > 0; }

    int m_0;
    int m_4;
    EScreenList *m_list;            // 0x08
};

typedef TArray<unsigned char> EByteArray;

class EByteSource {
public:
    void ReadAll(EByteArray &bytes);        // 0x006a9760
};

extern ERect g_wholeTexture;                // 0x007915fc
extern Color g_widgetShadowColor;           // 0x0079155c

static const float ICON_SIZE = 32.0f;

void EUIIcon::Load(const char *name, const char *file) // 0x00423040
{
    strncpy(m_name, name, 0xff);
    m_name[0xfe] = 0;
    m_texture = (unsigned int)g_game->m_resources->AddTexture(file, 1, 0);
    void *texture = g_game->m_resources->GetTexture((void *)m_texture, 0);
    g_game->m_renderer->GetTextureSize(texture, &m_width, &m_height);
}

EFont::EFont() // 0x004230e0
{
    m_glyphCount = 0;
    m_glyphs = 0;
    m_ascents = 0;
    m_pixels = 0;
    m_icons = 0;
    m_iconCount = 0;
    m_iconWidth = 0;
    m_12c = 0;
}

EFont::~EFont() // 0x00423160
{
    if (m_icons)
        delete[] (EMemStorage *)m_icons;
    if (m_ascents)
        delete[] (EMemStorage *)m_ascents;
    if (m_glyphs)
        delete[] m_glyphs;
    if (m_pixels)
        delete[] (EMemStorage *)m_pixels;
}

static int get_line_count(char **text) // 0x004232b0
{
    int count = 0;
    while (**text) {
        if (**text == '\n') {
            count++;
        } else {
            char *next = *text;
            next++;
            if (!*next)
                count++;
        }
        (*text)++;
    }
    return count;
}

// Returns the next line that is not empty and ends it with a 0.
inline char *NextLine(char **text) // 0x00426ee0
{
    if (!*text)
        return 0;
    while (**text == '\n' || **text == '\r')
        (*text)++;
    if (!**text)
        return 0;
    char *line = *text;
    while (**text && **text != '\n' && **text != '\r')
        (*text)++;
    if (**text) {
        **text = 0;
        (*text)++;
    }
    return line;
}

// Reads the list of the icons: a name and a texture on each line. OB-037: a line without a
// comma crashes.
void EFont::loadSpecialIcons() // 0x00423320
{
    TArray<char> contents(0, false);
    DiagnosticFile *file = g_diagnosticFileFactory->Open("WorkResource\\Textures\\icons\\UI_Icons\\IconPrefsPC.ini", 0x400, 1);
    if (!file) {
        m_iconCount = 0;
        return;
    }
    ((EByteSource *)file)->ReadAll(*(EByteArray *)&contents);
    file->Close();
    contents.Add(0);
    char *current = (char *)contents.m_data;
    char *line = 0;
    m_iconCount = get_line_count(&current);
    m_icons = new (0) EUIIcon[m_iconCount];
    current = (char *)contents.m_data;
    int number = 0;
    while ((line = NextLine(&current)) != 0) {
        char *name = strtok(line, ",");
        if (!name)
            break;
        char *path = strtok(0, ",");
        while (*path == ' ')
            path++;
        if (!path)
            break;
        m_icons[number].Load(name, path);
        number++;
    }
}

// How far the text goes above and below its line. Returns the sum.
float EFont::GetStringHeight(const char *text, int *above, int *below) // 0x004234f0
{
    int chars = strlen(text);
    int most = 0;
    int up = 0;
    for (int i = 0; i < chars; i++) {
        unsigned char c = text[i];
        if (c > 0x80)
            c = 'B';
        if (c == '/' && FindIconInString(text + i))
            continue;
        int index = m_glyphOf[c];
        EPixelRect *rect = GetCharRects(c);
        int upper = m_ascents[index].m_value;
        if (upper > up)
            up = upper;
        int rest = rect->GetHeight() - upper;
        if (rest > most)
            most = rest;
    }
    *above = up;
    *below = most;
    int total = up + most;
    return total;
}

EPixelRect *EFont::GetCharRects(unsigned char c) // 0x00423d80
{
    int index = m_glyphOf[c];
    return &m_glyphs[index];
}

unsigned int EFont::GetBaseline(unsigned char c) // 0x00423db0
{
    int index = m_glyphOf[c];
    unsigned int ascent = m_ascents[index].m_value;
    return ascent;
}

// If the first /name/ of the text is an icon. OB-035: a long name writes past the buffer.
bool EFont::FindIconInString(const char *text) // 0x00423df0
{
    if (!text)
        return false;
    char word[100];
    bool known;
    int chars;
    const char *start = text;
    if (*start != '/')
        start = strchr(start, '/');
    if (!start)
        return false;
    const char *begin = start;
    begin++;
    const char *stop = strchr(begin, '/');
    if (!stop) {
        return false;
    } else {
        chars = stop - begin;
        memcpy(word, begin, chars);
        word[chars] = 0;
        known = false;
        for (unsigned int i = 0; i < m_iconCount; i++) {
            if (!_stricmp(word, m_icons[i].m_name)) {
                known = true;
                break;
            }
        }
        if (known)
            return true;
    }
    return false;
}

// The width of the longest line. OB-036: the test for characters below 0 never succeeds.
unsigned int EFont::TextLength(const char *text) // 0x00423f00
{
    if (!text)
        return 0;
    unsigned int most = 0;
    unsigned int line = 0;
    for (; *text; text++) {
        unsigned char c = *text;
        if ((int)c < 0) {
            if ((int)c == -0x60)
                line += 6;
            else
                line += GetCharRects(' ')->GetWidth() + g_game->m_languageLayout->GetCount_52cc30();
            continue;
        }
        switch (c) {
        case ' ':
            line += 9;
            continue;
        case '\t':
            line += 0x24;
            continue;
        case '\n':
        case '\r':
            if (text[1] == '\n')
                continue;
            if (line > most)
                most = line;
            line = 0;
            continue;
        case '/':
            if (FindIconInString(text)) {
                text++;
                while (text && *text != '/')
                    text++;
                float w, iconHeight;
                GetIconDimensions(&w, &iconHeight);
                float scale = 1.0f - (1.0f - w / ICON_SIZE);
                line += (unsigned int)(w * scale + g_game->m_languageLayout->GetValue_52cbe0(false));
            } else {
                line += GetCharRects(c)->GetWidth() + 2;
            }
            break;
        default:
            line += GetCharRects(c)->GetWidth() + g_game->m_languageLayout->GetCount_52cc30();
            break;
        }
    }
    if (line > most)
        most = line;
    return most;
}

// Draws text at a place in the world. It fades with the distance. (OB-047)
void EFont::Display3dText(const EVec3 &pos, const char *text, float size, float range, const Color &color, const EVec2 &offset, int layer) // 0x004241c0
{
    if (!text)
        return;
    EVec3 at = g_game->GetCamera()->WorldToScreen(pos, false);
    float dist = at.z;
    if (dist <= 0.0 || dist > range)
        return;
    float alpha = Clamp((float)((1.0f - dist / range) * 0.8f + 0.2f), 0.0f, 1.0f);
    float size2 = size > 0.0 ? size * 1000.0f / dist : 1.0;
    EVec2 myScale(size2, size2);
    at.x += offset.x * size2;
    at.y += offset.y * size2;
    Color faded = color;
    faded.a = size > 0.0 ? alpha : 1.0f;
    DisplayText2(at.x, at.y, text, CENTER, &faded, 0, &myScale, layer, 0.0f, false, 0, 0.0f, 0);
}

void EFont::GetIconDimensions(float *width, float *height) // 0x00424340
{
    float width2 = GetCharRects('M')->GetWidth() * 1.1f;
    float height2 = GetCharRects('M')->GetHeight() * 1.1f;
    float scaleX = width2 / ICON_SIZE;
    float scaleY = height2 / ICON_SIZE;
    *width = ICON_SIZE * scaleX;
    *height = ICON_SIZE * scaleY;
}

static bool IsLongIcon(const char *text) // 0x00424cb0
{
    bool wide = strstr(text, "MapHighlightMark") != 0;
    if (!wide)
        wide = strstr(text, "OneUp") != 0;
    if (!wide)
        wide = strstr(text, "MaxLivesUp") != 0;
    return wide;
}

void EFont::SetUV(char c, float *u0, float *v0, float *u1, float *v1, int *ascent, int *width) // 0x00425ac0
{
    int index = m_glyphOf[c];
    EPixelRect glyph = m_glyphs[index];
    *ascent = m_ascents[index].m_value;
    float u = 1.0f / m_textureWidth;
    float stepY = 1.0f / m_textureHeight;
    *u0 = glyph.x0 * u;
    *v0 = 1.0f - glyph.y0 * stepY;
    *u1 = glyph.x1 * u;
    *v1 = 1.0f - glyph.y1 * stepY;
    *width = glyph.GetWidth() + g_game->m_languageLayout->GetCount_52cc30();
}

bool EFont::isStringInIconList(const char *name) // 0x00426280
{
    bool known = false;
    float total = 0.0f;
    for (unsigned int i = 0; i < m_iconCount; i++) {
        if (!_stricmp(name, m_icons[i].m_name)) {
            float w, iconHeight;
            GetIconDimensions(&w, &iconHeight);
            float scale = 1.0f - (1.0f - w / ICON_SIZE);
            total += (unsigned int)(w * scale) + (unsigned int)g_game->m_languageLayout->GetValue_52cbe0(false);
            known = true;
            break;
        }
    }
    return known;
}

// If an icon starts at a character of the text.
bool EFont::slashIsIcon(const char *text, unsigned int index) // 0x00426380
{
    unsigned int length = strlen(text);
    if (index > length || text[index] != '/')
        return false;
    const char *first = text + index;
    bool result = false;
    if (++first) {
        const char *end = strchr(first, '/');
        if (end) {
            char key[0x100];
            int iconLength = end - first;
            memcpy(key, first, iconLength);
            key[iconLength] = 0;
            result = isStringInIconList(key);
        }
    }
    if (!result) {
        char copy[0x100];
        strncpy(copy, first, 0xff);
        copy[0xfe] = 0;
        // the same with the text backwards, for an icon that ends here
        char *whole = _strrev(copy);
        char *start = strchr(whole, '/');
        if (start) {
            char *second = strchr(whole + 1, '/');
            if (second) {
                char part[0x100];
                int chars = second - start;
                memcpy(part, start, chars);
                char *other = _strrev(start);
                other[chars] = 0;
                result = isStringInIconList(other);
            }
        }
    }
    return result;
}

// Draws the icon that a text starts with. Returns how many characters of the text it takes.
int EFont::drawIcon(const char *text, float x, float y, int layer, const Color *color, int *width, const EVec2 *scale, bool realTime, bool tint) // 0x00424410
{
    EVec2 drawn(64.0f, 64.0f);
    g_game->m_resources->AnimateTextures();
    text++;
    const char *end = strchr(text, '/');
    Color theTone(1.0f, 1.0f, 1.0f, color ? color->a : 1.0f);
    if (tint && color)
        theTone = *color;
    if (!end)
        return 0;
    if (end[1] == '/')
        end++;
    char key[100];
    int chars = end - text;
    memcpy(key, text, chars);
    key[chars] = 0;
    float sizeX, pIconHeight;
    GetIconDimensions(&sizeX, &pIconHeight);
    EVec2 half(1.0f - sizeX / ICON_SIZE, 1.0f - pIconHeight / ICON_SIZE);
    half = *scale - half;
    for (unsigned int i = 0; i < m_iconCount; i++) {
        bool naked = false;
        naked = strlen(key) == 1 && !_stricmp(m_icons[i].m_name, "NakedButton");
        if (!_stricmp(key, m_icons[i].m_name) || naked) {
            *width = m_icons[i].m_width;
            int iconHeight2 = m_icons[i].m_height;
            EVec2 pivot(0.0f, 0.0f);
            EVec2 offset(0.0f, 0.0f);
            offset.x *= half.x;
            offset.y *= half.y;
            void *inTexture = 0;
            if (g_game->m_menus && g_game->m_menus->IsOpen() || realTime)
                inTexture = g_game->m_resources->AnimateTextureUnaffectedTime((void *)m_icons[i].m_texture);
            else
                inTexture = g_game->m_resources->GetTexture((void *)m_icons[i].m_texture, 0);
            unsigned int across, textureHeight;
            g_game->m_renderer->GetTextureSize(inTexture, (int *)&across, (int *)&textureHeight);
            EVec2 curTextureScale(drawn.x / across, drawn.y / textureHeight);
            curTextureScale *= half;
            g_game->m_sprites->AddSprite(inTexture, x, y - textureHeight * curTextureScale.y / 1.4f, layer, g_wholeTexture, &theTone, &pivot, &curTextureScale, 0.0f, 0, 0, 0, 0);
            if (naked) {
                float iLetter = 0.75f;
                EVec2 letterScale = *scale * iLetter;
                float u = 1.0f / m_textureWidth;
                float pixelY = 1.0f / m_textureHeight;
                unsigned char ch = key[0];
                int index = m_glyphOf[ch];
                EPixelRect glyph = m_glyphs[index];
                float top = m_ascents[index].m_value * letterScale.y;
                top += 2.0f;
                ERect oldArea(EVec2(glyph.x0 * u, glyph.y1 * pixelY), EVec2(glyph.x1 * u, glyph.y0 * pixelY));
                EVec2 theCenter(0.0f, 0.0f);
                bool thePivoted = false;
                EPixelRect *realBox = GetCharRects(ch);
                Color drawDark(0.0f, 0.0f, 0.0f, theTone.a);
                void *letters = g_game->m_resources->GetTexture((void *)m_texture, 0);
                g_game->m_sprites->AddSprite(letters, x + (0x24 - glyph.GetWidth()) * letterScale.x, y - top, layer + 1, oldArea, &drawDark, &theCenter, &letterScale, 0.0f, 0, thePivoted ? 2 : 0, 0, 0);
            }
            return chars + 1;
        }
    }
    return 0;
}

// Returns the width. Color, shadow, scale, pivot and area are optional. Text stops at the
// width if there is one.
float EFont::DisplayText2(float x, float y, const char *text, int flags, const Color *color, const Color *shadowColor, const EVec2 *scale, int layer, float maxWidth, bool realTime, const EVec2 *pivot, float angle, ETextArea *area) // 0x00424d20
{
    if (!text)
        return 0.0f;
    bool newShadow = flags & SHADOW ? true : false;
    bool curMonospace = flags & MONOSPACE ? true : false;
    bool bit4 = flags & 4 ? true : false;
    bool curTintIcons = flags & TINT_ICONS ? true : false;
    bool newShowIcons = flags & HIDE_ICONS ? false : true;
    if (flags & CENTER)
        x -= TextLength(text) / 2 * (scale ? scale->x : 1.0f);
    float penX = x;
    float penY = y;
    float newRight = maxWidth != 0.0 ? maxWidth + x : 0.0;
    float scaleX = scale ? scale->x : 1.0f;
    float newScaleY = scale ? scale->y : 1.0f;
    float w = GetCharRects('m')->GetWidth() * scaleX;
    float lineLineStep = newScaleY * 30.0f;
    float fontDu = 1.0f / m_textureWidth;
    float unitY = 1.0f / m_textureHeight;
    int useLength = strlen(text);
    for (int pos = 0; pos < useLength; pos++) {
        if (newRight != 0.0 && penX > newRight)
            break;
        switch (text[pos]) {
        case ' ':
            penX += curMonospace ? w : scaleX * 9.0f;
            continue;
        case (char)0xa0:
            penX += curMonospace ? w : scaleX * 6.0f;
            continue;
        case '\t': {
            unsigned int tab = (unsigned int)(w * 4.0f);
            unsigned int column = (unsigned int)(penX - x);
            if (tab > 0) {
                column = (column / tab + 1) * tab;
                penX = column + x;
            } else {
                penX = x;
            }
            continue;
        }
        case '\n':
        case '\r':
            if (text[pos + 1] == '\n')
                continue;
            penY += lineLineStep;
            penX = x;
            continue;
        case '/':
            float width2, iconHeight;
            GetIconDimensions(&width2, &iconHeight);
            float iconScale = scaleX - (1.0f - width2 / ICON_SIZE);
            float inIconX = penX;
            inIconX -= ICON_SIZE * iconScale;
            bool special = IsLongIcon(text);
            inIconX += g_game->m_languageLayout->GetValue_52cbe0(special);
            Color myTone(0.0f, 0.0f, 0.0f, 1.0f);
            if (color)
                myTone = *color;
            if (!newShowIcons)
                myTone.a = 0.0f;
            int myUsed = drawIcon(text + pos, inIconX, penY, layer, &myTone, &m_iconWidth, &(const EVec2 &)EVec2(scaleX, newScaleY), realTime, curTintIcons);
            if (myUsed > 0) {
                pos += myUsed;
                inIconX += ICON_SIZE * iconScale;
                inIconX += g_game->m_languageLayout->GetValue_52cbe0(special);
                bool found = strstr(text, "MapHighlightMark") != 0;
                if (found) {
                    inIconX += 6.0f;
                } else {
                    found = strstr(text, "OneUp") != 0;
                    if (!found)
                        found = strstr(text, "Enter") != 0;
                    if (found)
                        inIconX += 4.5f;
                    else
                        inIconX += 2.3f;
                }
                penX = inIconX;
                continue;
            }
        }
        unsigned char c = text[pos];
        int index = m_glyphOf[c];
        EPixelRect pixels = m_glyphs[index];
        float top = m_ascents[index].m_value * newScaleY;
        ERect oldArea(EVec2(pixels.x0 * fontDu, pixels.y1 * unitY), EVec2(pixels.x1 * fontDu, pixels.y0 * unitY));
        EVec2 anchor(0.0f, 0.0f);
        bool thePivoted = false;
        if (pivot) {
            anchor = *pivot;
            thePivoted = true;
        }
        const EVec2 *pivotPtr = scale ? &anchor : 0;
        float space = 0.0f;
        if (curMonospace)
            space = (w - pixels.GetWidth() * scaleX) / 2.0f;
        void *letters = g_game->m_resources->GetTexture((void *)m_texture, 0);
        g_game->m_sprites->AddSprite(letters, penX + space, penY - top, layer + (newShadow ? 1 : 0), oldArea, color, pivotPtr, scale, angle, 0, thePivoted ? 2 : 0, 0, 0);
        if (newShadow) {
            Color shadowTone = shadowColor ? *shadowColor : g_widgetShadowColor;
            float distance = 0.5f;
            g_game->m_sprites->AddSprite(letters, penX + scaleX + space + distance, penY - top - newScaleY, layer, oldArea, &shadowTone, pivotPtr, scale, angle, 0, thePivoted ? 2 : 0, 0, 0);
        }
        if (curMonospace)
            penX += w;
        else
            penX += (pixels.GetWidth() + g_game->m_languageLayout->GetCount_52cc30()) * scaleX;
        penX -= space;
    }
    if (area) {
        int top, under;
        GetStringHeight(text, &top, &under);
        float width = penX - x;
        float rise = top * newScaleY;
        area->m_topLeft.Set(x, y - rise);
        area->m_bottomRight.Set(x + width, y + under);
        if (!(g_game->m_88d8->IsActive() || g_game->m_88dc->IsActive()) || area->m_always)
            g_game->m_menus->m_textAreas.Add(*area);
    }
    return penX - x;
}

// Breaks text into lines that are not wider than a width. Returns the width of the widest one.
// OB-038: leaves out the space next to icons.
float EFont::WordWrap(const char *text, float maxWidth, TArray<EString> *lines, float scale) // 0x00426580
{
    char work[500];
    strncpy(work, text, sizeof(work) - 1);
    work[sizeof(work) - 1] = 0;
    int length = strlen(work);
    int curI = 0;
    int first = 0;
    float width = 0.0f;
    float best = 0.0f;
    while (curI < length) {
        if (curI < length) {
            while (work[curI] == ' ')
                curI++;
            if (curI >= length)
                break;
        }
        first = curI;
        while (width < maxWidth && work[curI] && work[curI] != '\n') {
            unsigned char c = work[curI];
            if (c == '/') {
                char *name = &work[curI + 1];
                char *end = strchr(name, '/');
                if (end) {
                    char tag[100];
                    int chars = end - name;
                    memcpy(tag, name, chars);
                    tag[chars] = 0;
                    bool known = false;
                    float added = 0.0f;
                    for (unsigned int k = 0; k < m_iconCount; k++) {
                        if (!_stricmp(tag, m_icons[k].m_name)) {
                            float w, iconHeight;
                            GetIconDimensions(&w, &iconHeight);
                            float iconScale = 1.0f - (1.0f - w / ICON_SIZE);
                            added += (unsigned int)(w * iconScale) + (unsigned int)g_game->m_languageLayout->GetValue_52cbe0(false);
                            known = true;
                            break;
                        }
                    }
                    if (known) {
                        float iconWidth, iconHeight;
                        GetIconDimensions(&iconWidth, &iconHeight);
                        width += iconWidth * scale;
                        int used = end - &work[curI] + 1;
                        curI += used;
                        continue;
                    }
                }
            }
            if ((int)c < 0)
                width += (GetCharRects(' ')->GetWidth() + g_game->m_languageLayout->GetCount_52cc30()) * scale;
            else if (c != ' ')
                width += (GetCharRects(c)->GetWidth() + g_game->m_languageLayout->GetCount_52cc30()) * scale;
            else
                width += scale * 9.0f;
            curI++;
        }
        if (work[curI] && work[curI + 1] && work[curI + 1] != ' ' && work[curI] != '\n') {
            // Goes back to a place where the line can break. Without one it also reads the character
            // before the line, which has no effect.
            int at = curI;
            bool actionItems = g_game->m_actionItems == (void *)g_game->m_mainMenu;
            bool atSlash = actionItems && work[at] == '/';
            while (work[at] != ' ' && !atSlash && work[at] != '-' && at >= first || slashIsIcon(work, at)) {
                at--;
                atSlash = actionItems && work[at] == '/';
            }
            if (!atSlash || work[at] != '-')
                at++;
            if (at > first)
                curI = at;
        }
        if (!work[curI + 1] || work[curI + 1] == ' ' || work[curI] == '\n')
            curI++;
        char line[0x100];
        int count = curI - first;
        memcpy(line, &work[first], count);
        if (line[count - 1] == '\n') {
            line[count - 1] = ' ';
            line[count] = 0;
        } else {
            line[count] = 0;
        }
        if (line[0])
            lines->AddFrom((const char *)line);
        width = 0.0f;
    }
    for (TArrayIterator<EString> it(*lines); it.IsValid(); it.Next()) {
        float lineWidth = TextLength(it.Get().GetText()) * scale;
        if (lineWidth > best)
            best = lineWidth;
    }
    return best;
}

// Loads the glyphs and the pixels of a font. The caller makes the texture.
bool EFont::Load(const char *path) // 0x00423640
{
    ELogFile file;
    unsigned short edges[4];
    int magic;
    unsigned int above;
    int size;
    int nameSize;
    ESplitText nameParts(path, '.');
    char theName[0x104];
    sprintf_safe(theName, sizeof(theName), "%s_lin.%s", nameParts.Get(0), nameParts.Get(1));
    if (!file.OpenLog(theName, 0))
        return false;
    file.Read(&magic, sizeof(magic), 1);
    if (magic != 'DFFF') {
        file.Close();
        return false;
    }
    file.Read(&m_version, sizeof(m_version), 1);
    file.Read(&m_glyphCount, sizeof(m_glyphCount), 1);
    if (!m_glyphCount) {
        file.Close();
        return false;
    }
    file.Read(m_glyphOf, 1, sizeof(m_glyphOf));
    m_glyphs = new (0) EPixelRect[m_glyphCount];
    m_ascents = new (0) EFontAscent[m_glyphCount];
    for (unsigned int i = 0; i < m_glyphCount; i++) {
        file.Read(edges, sizeof(edges[0]), 4);
        m_glyphs[i] = EPixelRect(edges[0], edges[1], edges[2], edges[3]);
        file.Read(&above, sizeof(above), 1);
        m_ascents[i].m_value = above;
    }
    file.Read(&m_format, sizeof(m_format), 1);
    file.Read(&size, sizeof(size), 1);
    m_textureWidth = size;
    file.Read(&size, sizeof(size), 1);
    m_textureHeight = size;
    if (m_format == FORMAT_COLOR) {
        m_pixels = (unsigned int *)new (0) EMemStorage[m_textureWidth * m_textureHeight * 4];
        file.Read(m_pixels, m_textureWidth * m_textureHeight * 4, 1);
    } else if (m_format == FORMAT_COLOR_1) {
        m_pixels = (unsigned int *)new (0) EMemStorage[m_textureWidth * m_textureHeight * 4];
        file.Read(m_pixels, m_textureWidth * m_textureHeight * 4, 1);
    } else if (m_format == FORMAT_ALPHA) {
        m_pixels = (unsigned int *)new (0) EMemStorage[m_textureWidth * m_textureHeight * 4];
        for (int j = 0; j < m_textureWidth * m_textureHeight; j++) {
            unsigned char alpha;
            file.Read(&alpha, 1, 1);
            m_pixels[j] = alpha << 24 | 0xffffff;
        }
        m_format = FORMAT_COLOR;
    } else {
        file.Close();
        return false;
    }
    file.Close();
    nameSize = strlen(theName) + 1;
    m_name = (char *)new (0) EMemStorage[nameSize];
    strncpy(m_name, theName, nameSize);
    loadSpecialIcons();
    return true;
}
