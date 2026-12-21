// 2D overlay sprite updates reconstructed from the supported Steam PE32.
// Sprite field names are provisional.
#include "engine.h"
#include "classes.h"

void EOverlay::FadeSprite(void *sprite, bool in, int frames) // 0x005591a0
{
    EListNode *node = GetSprites();
    while (node) {
        EOverlaySprite *s = (EOverlaySprite *)ListNext(node);
        if (s->m_handle == sprite) {
            s->m_fadeIn = in;
            s->m_fadeFrames = frames;
        }
    }
}

void EOverlay::SetSpriteColor(void *sprite, Color color) // 0x00559200
{
    EListNode *node = GetSprites();
    while (node) {
        EOverlaySprite *s = (EOverlaySprite *)ListNext(node);
        if (s->m_handle == sprite) {
            s->m_color = color;
            break;
        }
    }
}
