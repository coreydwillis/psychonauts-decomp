// Flat images on the screen. Names are provisional.
#include "engine.h"
#include "classes.h"
#include "draw_state.h"
#include "profile_scope.h"
#include "sprites.h"

static EProfileGroup s_profile;     // 0x00786b68

int ColorToInt(const Color &color) // 0x0041c510
{
    unsigned int r = RoundToInt(color.r * 255.0);
    unsigned int g = RoundToInt(color.g * 255.0);
    unsigned int b = RoundToInt(color.b * 255.0);
    unsigned int a = RoundToInt(color.a * 255.0);
    return (a << 24) | (r << 16) | (g << 8) | b;
}

ESpriteManager::ESpriteManager() // 0x0047c640
    : m_order(0), m_orderCapacity(0), m_count(0), m_lastCount(0), m_buffer(0)
{
    m_sprites = new EDataArray<ESprite>("Sprites", 0x80, 1, 0x13);
    for (unsigned int i = 0; i < NUM_BUFFERS; i++)
        m_vertices[i] = g_game->m_renderer->CreateVertices(5, MAX_VERTICES, 2, "renderSprite");
}

ESpriteManager::~ESpriteManager() // 0x0047c710
{
    delete m_sprites;
    m_sprites = 0;
    delete[] m_order;
    m_order = 0;
    for (unsigned int i = 0; i < NUM_BUFFERS; i++)
        g_game->m_renderer->ReleaseVertices(m_vertices[i]);
}

void ESpriteManager::Draw(void *texture, float x, float y, int layer, const ERect &part, const Color *color, const Vector2 *pivot, const Vector2 *scale, float angle, const Vector2 *shown, int flags, int unknown, ERect *bounds) // 0x0047c7c0
{
    if (!texture || (color && color->a == 0.0))
        return;
    unsigned int width, height;
    g_game->m_renderer->GetTextureSize(texture, (int *)&width, (int *)&height);
    float fWidth = (float)width;
    float fHeight = (float)height;
    if (x >= 640.0 || x + fWidth <= 0.0 || y >= 480.0 || y + fHeight <= 0.0)
        return;
    unsigned int id = m_sprites->ElementNew();
    if (!id)
        return;
    ESprite *sprite = m_sprites->ElementGet(id);
    sprite->m_texture = texture;
    sprite->m_layer = layer;
    sprite->m_part = part;
    sprite->m_color = color ? ColorToInt(*color) : -1;
    sprite->m_flags = flags;
    sprite->m_8 = unknown;
    float w = fWidth * sprite->m_part.GetWidth();
    float h = fHeight * sprite->m_part.GetHeight();
    sprite->m_corners[0] = Vector2(x, y + h);
    sprite->m_corners[1] = Vector2(x + w, y + h);
    sprite->m_corners[2] = Vector2(x, y);
    sprite->m_corners[3] = Vector2(x + w, y);
    if (g_game->m_renderer->GetTextureFlags(texture) & 4) {
        // The part is given in points.
        sprite->m_part.x0 *= fWidth;
        sprite->m_part.x1 *= fWidth;
        sprite->m_part.y0 *= fHeight;
        sprite->m_part.y1 *= fHeight;
    }
    if (shown) {
        sprite->m_corners[2].y += (1.0f - shown->y) * fHeight;
        sprite->m_corners[3].y += (1.0f - shown->y) * fHeight;
        sprite->m_corners[3].x -= (1.0f - shown->x) * fWidth;
        sprite->m_corners[1].x -= (1.0f - shown->x) * fWidth;
        sprite->m_part.y1 += 1.0f - shown->y;
        sprite->m_part.x1 -= 1.0f - shown->x;
    }
    EMatrix matrix = g_identityMatrix;
    if (pivot) {
        Vector2 origin = (flags & ESprite::FIXED_PIVOT) ? *pivot : Vector2(x + pivot->x, y + pivot->y);
        matrix.Translate(origin.x, origin.y, 0.0f);
        if (scale)
            matrix.ScaleAxes(scale->x, scale->y, 1.0f);
        if (angle != 0.0)
            matrix.RotateZ(angle);
        matrix.Translate(-origin.x, -origin.y, 0.0f);
        for (int i = 0; i < 4; i++) {
            Vector3 corner = matrix.TransformPoint(Vector3(sprite->m_corners[i].x, sprite->m_corners[i].y, 0.0f));
            sprite->m_corners[i].Set(corner.x, corner.y);
        }
    }
    if (bounds) {
        float left = sprite->m_corners[0].x;
        float top = sprite->m_corners[0].y;
        for (unsigned int i = 1; i < 4; i++) {
            if (sprite->m_corners[i].x < left)
                left = sprite->m_corners[i].x;
            if (sprite->m_corners[i].y < top)
                top = sprite->m_corners[i].y;
        }
        bounds->x0 = left;
        bounds->y0 = top;
        float right = sprite->m_corners[0].x;
        float bottom = sprite->m_corners[0].y;
        for (unsigned int j = 1; j < 4; j++) {
            if (sprite->m_corners[j].x > right)
                right = sprite->m_corners[j].x;
            if (sprite->m_corners[j].y > bottom)
                bottom = sprite->m_corners[j].y;
        }
        bounds->x1 = right;
        bounds->y1 = bottom;
    }
}

// The images of a lower layer come first, and those with the same texture together.
static bool IsDrawnLater(ESprite *a, ESprite *b) // 0x0047d990
{
    ESprite *first = a;
    ESprite *second = b;
    if (first->m_layer != second->m_layer)
        return first->m_layer > second->m_layer;
    else
        return first->m_texture > second->m_texture;
}

// Sorts the images and makes two triangles of each. Does not check that they fit (OB-027).
void ESpriteManager::FillVertices() // 0x0047d010
{
    if (m_sprites->m_count == 0)
        return;
    if (!m_order || m_orderCapacity < m_sprites->m_capacity) {
        delete[] m_order;
        m_order = 0;
        m_order = new ESpriteId[m_sprites->m_capacity];
        m_orderCapacity = m_sprites->m_capacity;
    }
    m_count = 0;
    int i;
    ESprite *entity;
    for (i = 0, entity = &m_sprites->m_data[i]; i <= m_sprites->m_lastIndex; i++, entity++) {
        if (m_sprites->ElementIsUsed(entity)) {
            m_order[m_count] .m_id = entity->m_dataId;
            m_count++;
        }
    }
    m_sprites->SortIds((unsigned int *)m_order, m_count, IsDrawnLater);
    m_buffer = (m_buffer + 1) % NUM_BUFFERS;
    ESpriteVertex *vertices = (ESpriteVertex *)g_game->m_renderer->LockVertices(m_vertices[m_buffer], MAX_VERTICES, 0, 0);
    int vertexIndex = 0;
    int numVertices = m_count * VERTICES_PER_SPRITE;
    int spriteIndex = 0;
    int sprites = numVertices / VERTICES_PER_SPRITE;
    for (int j = 0; j < sprites; j++, spriteIndex++) {
        ESprite *sprite = m_sprites->ElementGet(m_order[spriteIndex].m_id);
        int diffuse = sprite->m_color;
        if (g_game->m_228 == 0 && (sprite->m_flags & ESprite::BLACK_IN_MODE_0))
            diffuse = 0;
        if (g_game->m_228 == 4 && !(sprite->m_flags & ESprite::BLACK_IN_MODE_0))
            diffuse = 0;
#define ADD_VERTEX(corner, side, edge) \
        vertices[vertexIndex].x = sprite->m_corners[corner].x; \
        vertices[vertexIndex].y = sprite->m_corners[corner].y; \
        vertices[vertexIndex].z = 0.0f; \
        vertices[vertexIndex].color = diffuse; \
        vertices[vertexIndex].u = sprite->m_part.side; \
        vertices[vertexIndex].v = sprite->m_part.edge; \
        vertexIndex++
        ADD_VERTEX(0, x0, y0);
        ADD_VERTEX(1, x1, y0);
        ADD_VERTEX(3, x1, y1);
        ADD_VERTEX(0, x0, y0);
        ADD_VERTEX(3, x1, y1);
        ADD_VERTEX(2, x0, y1);
#undef ADD_VERTEX
    }
    g_game->m_renderer->UnlockVertices(m_vertices[m_buffer]);
}

// The places are given in points of a screen of 640 by 480.
void ESpriteManager::DrawAll(const Vector2 *offset, const Vector2 *scale) // 0x0047d510
{
    EProfileScope curProfile("Draw Sprites", &s_profile);
    if (m_count == 0)
        return;
    const int indicesPerSpriteInfo = 6;
    const int SPRITES_PER_DRAW = 340;
    const int MAX_INDICES = SPRITES_PER_DRAW * 6;
    unsigned short minVertex = 0;
    int stride;                     // never used
    EDrawState theState;
    theState.SetDefaults();
    theState.m_cullMode = 1;
    theState.m_depthTest = false;
    theState.m_depthWrite = false;
    g_game->m_renderer->SetDrawState(theState);
    Vector2 zoom(1.0f, 1.0f);
    Vector2 spritePosition = g_origin;
    Vector2 resolution(640.0f, 480.0f);
    if (offset)
        spritePosition = *offset;
    if (scale)
        zoom *= *scale;
    g_game->SetScreenTransform(zoom, spritePosition, resolution);
    ETextureState texState;
    texState.m_wrap = ETextureState::CLAMP;
    int pendingFirst = 0;
    int amount = 0;
    for (int i = 0; i < m_count; i++) {
        ESprite *sprite = m_sprites->ElementGet(m_order[i].m_id);
        amount++;
        if (sprite->m_8) {
            DrawSpecial(sprite);
            pendingFirst = i + 1;
            amount = 0;
            continue;
        }
        if (sprite->m_part.x1 > 1.0 || sprite->m_part.y1 > 1.0 || sprite->m_part.x0 < -1.0 || sprite->m_part.y0 < -1.0)
            texState.m_wrap = ETextureState::REPEAT;
        else
            texState.m_wrap = ETextureState::CLAMP;
        // Images with the same settings are drawn together.
        ESprite *following = i < m_count - 1 ? m_sprites->ElementGet(m_order[i + 1].m_id) : 0;
        if (!following || following->m_texture != sprite->m_texture || following->m_8
            || (sprite->m_flags & ESprite::OTHER_SHADER) != (following->m_flags & ESprite::OTHER_SHADER)
            || texState.m_wrap == ETextureState::REPEAT) {
            int numVertices = amount * 4;
            int numIndices = numVertices * indicesPerSpriteInfo;
            int numBatches = numIndices / MAX_INDICES + 1;
            texState.m_texture = sprite->m_texture;
            g_game->m_renderer->SetTextureStates(&texState, 1);
            if (sprite->m_flags & ESprite::OTHER_SHADER)
                g_game->m_renderer->SetPixelShader(g_game->m_spriteShader);
            g_game->m_renderer->DrawStreams(3, 1, &m_vertices[m_buffer], amount * VERTICES_PER_SPRITE, pendingFirst * VERTICES_PER_SPRITE);
            if (sprite->m_flags & ESprite::OTHER_SHADER)
                g_game->m_renderer->SetPixelShader(g_game->m_screenPixelShader);
            pendingFirst = i + 1;
            amount = 0;
        }
    }
}

void ESpriteManager::Clear() // 0x0047d930
{
    m_sprites->ElementDeleteAll();
    m_lastCount = m_count;
    m_count = 0;
}

void ESpriteManager::ResetCapacity() // 0x0047d960
{
    m_sprites->ResetCapacity(false);
}

void ESpriteManager::DrawSpecial(ESprite *sprite) // 0x0047d980
{
}

void EMatrix::Translate(float x, float y, float z) // 0x0047e110
{
    m[3][0] = m[0][0] * x + m[1][0] * y + m[2][0] * z + m[3][0];
    m[3][1] = m[0][1] * x + m[1][1] * y + m[2][1] * z + m[3][1];
    m[3][2] = m[0][2] * x + m[1][2] * y + m[2][2] * z + m[3][2];
    m[3][3] = m[0][3] * x + m[1][3] * y + m[2][3] * z + m[3][3];
}

// "size" is that of the screen in the units of the vertices.
void GameApp::SetScreenTransform(const Vector2 &scale, const Vector2 &offset, const Vector2 &size) // 0x00528530
{
    m_renderer->SetVertexShader(m_screenVertexShader);
    SetTransform(g_screenMatrix);
    EShaderConstant scale1(scale.x * 2.0f / size.x, -scale.y * 2.0f / size.y, 1.0f, 1.0f);
    m_renderer->SetVertexConstants(10, &scale1, 1);
    EShaderConstant offset1(offset.x * 2.0f / size.x + -1.0f, 1.0f - offset.y * 2.0f / size.y, 0.0f, 0.0f);
    m_renderer->SetVertexConstants(11, &offset1, 1);
    g_game->m_renderer->SetPixelShader(m_screenPixelShader);
}

void GameApp::SetTransform(const EMatrix &matrix) // 0x0051d050
{
    m_renderer->SetVertexConstants(2, (const EShaderConstant *)&matrix, 1);
}
