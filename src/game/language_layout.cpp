// Per-language layout of the menus and the HUD, reconstructed from the supported
// Steam PE32. The one instance hangs off g_game at 0x1e0. Each getter returns a
// screen position, a text scale or a single measure for one element of one screen;
// languages 1 and 2 mostly have layouts of their own. What each value places is not
// identified yet, so the names carry the kind of value and the address.
#include "engine.h"

class ELanguageLayout {
public:
    float GetValue_52a710();
    Vector2 GetPosition_52a760();
    Vector2 GetScale_52a7f0();
    Vector2 GetPosition_52a870();
    Vector2 GetScale_52a900();
    Vector2 GetPosition_52a990();
    Vector2 GetScale_52aa20();
    float GetValue_52aab0();
    float GetValue_52ab00();
    Vector2 GetScale_52ab50();
    Vector2 GetPosition_52abd0();
    float GetValue_52ac50();
    float GetValue_52aca0();
    Vector2 GetScale_52acf0();
    float GetValue_52ad60();
    float GetValue_52adc0();
    Vector2 GetScale_52ae10();
    Vector2 GetPosition_52ae90();
    Vector2 GetPosition_52af10();
    Vector2 GetPosition_52af80();
    Vector2 GetPosition_52b000();
    Vector2 GetPosition_52b090();
    Vector2 GetPosition_52b110();
    Vector2 GetPosition_52b180();
    Vector2 GetPosition_52b200();
    Vector2 GetScale_52b2e0();
    float GetValue_52b360();
    float GetValue_52b3b0();
    float GetValue_52b400();
    float GetValue_52b450();
    Vector2 GetPosition_52b4a0();
    Vector2 GetScale_52b510();
    float GetValue_52b580();
    Vector2 GetPosition_52b5d0();
    Vector2 GetPosition_52b640();
    Vector2 GetPosition_52b6b0();
    Vector2 GetPosition_52b720();
    float GetValue_52b790();
    Vector2 GetScale_52b7e0();
    Vector2 GetPosition_52b860();
    Vector2 GetScale_52b8f0();
    Vector2 GetPosition_52b960();
    Vector2 GetPosition_52b9e0();
    float GetValue_52ba60();
    Vector2 GetPosition_52bac0();
    Vector2 GetPosition_52bb30();
    Vector2 GetScale_52bbc0();
    Vector2 GetScale_52bc40();
    Vector2 GetPosition_52bcc0();
    Vector2 GetPosition_52bd50();
    float GetValue_52bdd0();
    Vector2 GetPosition_52be20();
    Vector2 GetPosition_52be90();
    Vector2 GetPosition_52bf10();
    Vector2 GetPosition_52bf90();
    float GetValue_52c010();
    Vector2 GetPosition_52c060();
    Vector2 GetPosition_52c0d0();
    Vector2 GetScale_52c140();
    Vector2 GetPosition_52c1b0();
    Vector2 GetPosition_52c240();
    float GetValue_52c2d0();
    Vector2 GetPosition_52c330();
    Vector2 GetPosition_52c3a0();
    Vector2 GetPosition_52c420();
    Vector2 GetPosition_52c4a0();
    Vector2 GetPosition_52c520();
    Vector2 GetPosition_52c590();
    Vector2 GetPosition_52c610();
    Vector2 GetPosition_52c690();
    float GetValue_52c710();
    Vector2 GetScale_52c760();
    Vector2 GetPosition_52c7e0();
    Vector2 GetPosition_52c850();
    Vector2 GetPosition_52c8c0();
    Vector2 GetPosition_52c940();
    float GetValue_52c9c0();
    Vector2 GetScale_52ca10();
    Vector2 GetPosition_52ca90();
    Vector2 GetPosition_52cb00();
    Vector2 GetPosition_52cb70();
    Vector2 GetScale_52ccc0();
    Vector2 GetPosition_52cd30();
    Vector2 GetPosition_52cda0();
    Vector2 GetPosition_52ce10();
    Vector2 GetPosition_52ce80();
    Vector2 GetPosition_52cef0();
    Vector2 GetPosition_52cf60();
    Vector2 GetPosition_52cfe0();
    void *GetResource_52b280();
    int GetCount_52cc30();
    float GetValue_52cbe0(bool extra);
    float GetValue_52cc80();
};

float ELanguageLayout::GetValue_52a710() // 0x0052a710
{
    float result = 0.0f;
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result = -33.0f;
        break;
    default:
        result = -28.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52a760() // 0x0052a760
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 2:
        result.x = 20.0f;
        result.y = 440.0f;
        break;
    case 1:
        result.x = 50.0f;
        result.y = 440.0f;
        break;
    default:
        result.x = 70.0f;
        result.y = 450.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetScale_52a7f0() // 0x0052a7f0
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 0.8f;
        result.y = 0.8f;
        break;
    default:
        result.x = 0.85f;
        result.y = 0.85f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52a870() // 0x0052a870
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 2:
        result.x = 260.0f;
        result.y = 440.0f;
        break;
    case 1:
        result.x = 285.0f;
        result.y = 440.0f;
        break;
    default:
        result.x = 270.0f;
        result.y = 450.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetScale_52a900() // 0x0052a900
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 2:
        result.x = 0.75f;
        result.y = 0.75f;
        break;
    case 1:
        result.x = 0.8f;
        result.y = 0.8f;
        break;
    default:
        result.x = 0.8f;
        result.y = 0.8f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52a990() // 0x0052a990
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 2:
        result.x = 470.0f;
        result.y = 440.0f;
        break;
    case 1:
        result.x = 445.0f;
        result.y = 440.0f;
        break;
    default:
        result.x = 460.0f;
        result.y = 450.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetScale_52aa20() // 0x0052aa20
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 2:
        result.x = 0.75f;
        result.y = 0.75f;
        break;
    case 1:
        result.x = 0.8f;
        result.y = 0.8f;
        break;
    default:
        result.x = 0.8f;
        result.y = 0.8f;
        break;
    }
    return result;
}

float ELanguageLayout::GetValue_52aab0() // 0x0052aab0
{
    float result = 0.0f;
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result = 280.0f;
        break;
    default:
        result = 200.0f;
        break;
    }
    return result;
}

float ELanguageLayout::GetValue_52ab00() // 0x0052ab00
{
    float result = 0.0f;
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result = 300.0f;
        break;
    default:
        result = 250.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetScale_52ab50() // 0x0052ab50
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 1.25f;
        result.y = 1.25f;
        break;
    default:
        result.x = 1.3f;
        result.y = 1.3f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52abd0() // 0x0052abd0
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 325.0f;
        result.y = 360.0f;
        break;
    default:
        result.x = 325.0f;
        result.y = 370.0f;
        break;
    }
    return result;
}

float ELanguageLayout::GetValue_52ac50() // 0x0052ac50
{
    float result = 0.0f;
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result = 240.0f;
        break;
    default:
        result = 270.0f;
        break;
    }
    return result;
}

float ELanguageLayout::GetValue_52aca0() // 0x0052aca0
{
    float result = 0.0f;
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result = 3.5f;
        break;
    default:
        result = 2.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetScale_52acf0() // 0x0052acf0
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 2:
        result.x = 0.84f;
        result.y = 0.84f;
        break;
    default:
        result.x = 0.87f;
        result.y = 0.87f;
        break;
    }
    return result;
}

float ELanguageLayout::GetValue_52ad60() // 0x0052ad60
{
    float result = 0.0f;
    switch (g_game->GetLanguage()) {
    case 1:
        result = 0.0f;
        break;
    case 2:
        result = -2.0f;
        break;
    default:
        result = 10.0f;
        break;
    }
    return result;
}

float ELanguageLayout::GetValue_52adc0() // 0x0052adc0
{
    float result = 0.0f;
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result = -2.0f;
        break;
    default:
        result = 0.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetScale_52ae10() // 0x0052ae10
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 0.58f;
        result.y = 0.58f;
        break;
    default:
        result.x = 0.6f;
        result.y = 0.6f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52ae90() // 0x0052ae90
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 18.0f;
        result.y = 48.0f;
        break;
    default:
        result.x = 32.0f;
        result.y = 7.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52af10() // 0x0052af10
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 89.0f;
        result.y = 10.0f;
        break;
    default:
        result.x = 84.0f;
        result.y = 0.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52af80() // 0x0052af80
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 184.0f;
        result.y = 40.0f;
        break;
    default:
        result.x = 173.0f;
        result.y = 32.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52b000() // 0x0052b000
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
        result.x = 279.0f;
        result.y = 9.0f;
        break;
    case 2:
        result.x = 270.0f;
        result.y = 9.0f;
        break;
    default:
        result.x = 262.0f;
        result.y = 15.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52b090() // 0x0052b090
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 362.0f;
        result.y = 29.0f;
        break;
    default:
        result.x = 357.0f;
        result.y = 25.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52b110() // 0x0052b110
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 0.0f;
        result.y = 173.0f;
        break;
    default:
        result.x = 0.0f;
        result.y = 175.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52b180() // 0x0052b180
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 130.0f;
        result.y = 180.0f;
        break;
    default:
        result.x = 125.0f;
        result.y = 190.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52b200() // 0x0052b200
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 248.0f;
        result.y = 190.0f;
        break;
    default:
        result.x = 230.0f;
        result.y = 190.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetScale_52b2e0() // 0x0052b2e0
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 0.635f;
        result.y = 0.635f;
        break;
    default:
        result.x = 0.85f;
        result.y = 0.85f;
        break;
    }
    return result;
}

float ELanguageLayout::GetValue_52b360() // 0x0052b360
{
    float result = 0.0f;
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result = 94.0f;
        break;
    default:
        result = 100.0f;
        break;
    }
    return result;
}

float ELanguageLayout::GetValue_52b3b0() // 0x0052b3b0
{
    float result = 0.0f;
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result = 235.0f;
        break;
    default:
        result = 220.0f;
        break;
    }
    return result;
}

float ELanguageLayout::GetValue_52b400() // 0x0052b400
{
    float result = 0.0f;
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result = 260.0f;
        break;
    default:
        result = 240.0f;
        break;
    }
    return result;
}

float ELanguageLayout::GetValue_52b450() // 0x0052b450
{
    float result = 0.0f;
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result = 30.0f;
        break;
    default:
        result = 35.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52b4a0() // 0x0052b4a0
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 2:
        result.x = 270.0f;
        result.y = 138.0f;
        break;
    default:
        result.x = 270.0f;
        result.y = 115.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetScale_52b510() // 0x0052b510
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 2:
        result.x = 0.92f;
        result.y = 0.92f;
        break;
    default:
        result.x = 1.15f;
        result.y = 1.15f;
        break;
    }
    return result;
}

float ELanguageLayout::GetValue_52b580() // 0x0052b580
{
    float result = 0.0f;
    switch (g_game->GetLanguage()) {
    case 2:
        result = 43.0f;
        break;
    default:
        result = 45.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52b5d0() // 0x0052b5d0
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 2:
        result.x = 163.0f;
        result.y = 0.0f;
        break;
    default:
        result.x = 138.0f;
        result.y = 0.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52b640() // 0x0052b640
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 2:
        result.x = 100.0f;
        result.y = 0.0f;
        break;
    default:
        result.x = 70.0f;
        result.y = 0.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52b6b0() // 0x0052b6b0
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 2:
        result.x = 173.0f;
        result.y = 0.0f;
        break;
    default:
        result.x = 138.0f;
        result.y = 0.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52b720() // 0x0052b720
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 2:
        result.x = 208.0f;
        result.y = 0.0f;
        break;
    default:
        result.x = 170.0f;
        result.y = 0.0f;
        break;
    }
    return result;
}

float ELanguageLayout::GetValue_52b790() // 0x0052b790
{
    float result = 0.0f;
    switch (g_game->GetLanguage()) {
    case 2:
        result = 110.0f;
        break;
    default:
        result = 90.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetScale_52b7e0() // 0x0052b7e0
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 0.7f;
        result.y = 0.7f;
        break;
    default:
        result.x = 0.8f;
        result.y = 0.8f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52b860() // 0x0052b860
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 2:
        result.x = 105.0f;
        result.y = 390.0f;
        break;
    case 1:
        result.x = 108.0f;
        result.y = 390.0f;
        break;
    default:
        result.x = 325.0f;
        result.y = 390.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetScale_52b8f0() // 0x0052b8f0
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 2:
        result.x = 0.75f;
        result.y = 0.75f;
        break;
    default:
        result.x = 0.9f;
        result.y = 0.9f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52b960() // 0x0052b960
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 2:
        result.x = 0.0f;
        result.y = 122.0f;
        break;
    case 1:
        result.x = 0.0f;
        result.y = 118.0f;
        break;
    default:
        result.x = 0.0f;
        result.y = 105.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52b9e0() // 0x0052b9e0
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 2.0f;
        result.y = 0.6f;
        break;
    default:
        result.x = 2.0f;
        result.y = 0.4f;
        break;
    }
    return result;
}

float ELanguageLayout::GetValue_52ba60() // 0x0052ba60
{
    float result = 0.0f;
    switch (g_game->GetLanguage()) {
    case 2:
        result = 420.0f;
        break;
    case 1:
        result = 420.0f;
        break;
    default:
        result = 427.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52bac0() // 0x0052bac0
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 368.0f;
        result.y = 0.0f;
        break;
    default:
        result.x = 373.0f;
        result.y = 0.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52bb30() // 0x0052bb30
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 2:
        result.x = 470.0f;
        result.y = 436.0f;
        break;
    case 1:
        result.x = 476.0f;
        result.y = 436.0f;
        break;
    default:
        result.x = 490.0f;
        result.y = 436.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetScale_52bbc0() // 0x0052bbc0
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 0.7f;
        result.y = 0.7f;
        break;
    default:
        result.x = 0.8f;
        result.y = 0.8f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetScale_52bc40() // 0x0052bc40
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 0.6f;
        result.y = 0.6f;
        break;
    default:
        result.x = 0.85f;
        result.y = 0.85f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52bcc0() // 0x0052bcc0
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 2:
        result.x = 450.0f;
        result.y = 410.0f;
        break;
    case 1:
        result.x = 470.0f;
        result.y = 410.0f;
        break;
    default:
        result.x = 400.0f;
        result.y = 445.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52bd50() // 0x0052bd50
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 549.0f;
        result.y = 463.0f;
        break;
    default:
        result.x = 552.0f;
        result.y = 442.0f;
        break;
    }
    return result;
}

float ELanguageLayout::GetValue_52bdd0() // 0x0052bdd0
{
    float result = 0.0f;
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result = 0.8f;
        break;
    default:
        result = 0.9f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52be20() // 0x0052be20
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 0.0f;
        result.y = 390.0f;
        break;
    default:
        result.x = 0.0f;
        result.y = 430.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52be90() // 0x0052be90
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 2:
        result.x = 35.0f;
        result.y = 0.0f;
        break;
    case 1:
        result.x = 64.0f;
        result.y = 0.0f;
        break;
    default:
        result.x = 85.0f;
        result.y = 0.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52bf10() // 0x0052bf10
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 530.0f;
        result.y = 360.0f;
        break;
    default:
        result.x = 420.0f;
        result.y = 360.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52bf90() // 0x0052bf90
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 150.0f;
        result.y = 180.0f;
        break;
    default:
        result.x = 170.0f;
        result.y = 180.0f;
        break;
    }
    return result;
}

float ELanguageLayout::GetValue_52c010() // 0x0052c010
{
    float result = 0.0f;
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result = 160.0f;
        break;
    default:
        result = 125.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52c060() // 0x0052c060
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 110.0f;
        result.y = 0.0f;
        break;
    default:
        result.x = 200.0f;
        result.y = 0.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52c0d0() // 0x0052c0d0
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 380.0f;
        result.y = 0.0f;
        break;
    default:
        result.x = 330.0f;
        result.y = 0.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetScale_52c140() // 0x0052c140
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 2:
        result.x = 0.8f;
        result.y = 0.8f;
        break;
    default:
        result.x = 0.87f;
        result.y = 0.87f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52c1b0() // 0x0052c1b0
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 2:
        result.x = 95.0f;
        result.y = 170.0f;
        break;
    case 1:
        result.x = 120.0f;
        result.y = 170.0f;
        break;
    default:
        result.x = 140.0f;
        result.y = 170.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52c240() // 0x0052c240
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 2:
        result.x = 540.0f;
        result.y = 360.0f;
        break;
    case 1:
        result.x = 520.0f;
        result.y = 360.0f;
        break;
    default:
        result.x = 450.0f;
        result.y = 360.0f;
        break;
    }
    return result;
}

float ELanguageLayout::GetValue_52c2d0() // 0x0052c2d0
{
    float result = 0.0f;
    switch (g_game->GetLanguage()) {
    case 2:
        result = 77.0f;
        break;
    case 1:
        result = 54.0f;
        break;
    default:
        result = 54.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52c330() // 0x0052c330
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 110.0f;
        result.y = 0.0f;
        break;
    default:
        result.x = 200.0f;
        result.y = 0.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52c3a0() // 0x0052c3a0
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 2:
        result.x = 350.0f;
        result.y = 0.0f;
        break;
    case 1:
        result.x = 370.0f;
        result.y = 0.0f;
        break;
    default:
        result.x = 330.0f;
        result.y = 0.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52c420() // 0x0052c420
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 500.0f;
        result.y = 360.0f;
        break;
    default:
        result.x = 420.0f;
        result.y = 360.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52c4a0() // 0x0052c4a0
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 140.0f;
        result.y = 170.0f;
        break;
    default:
        result.x = 170.0f;
        result.y = 170.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52c520() // 0x0052c520
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 110.0f;
        result.y = 0.0f;
        break;
    default:
        result.x = 200.0f;
        result.y = 0.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52c590() // 0x0052c590
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 2:
        result.x = 335.0f;
        result.y = 0.0f;
        break;
    case 1:
        result.x = 370.0f;
        result.y = 0.0f;
        break;
    default:
        result.x = 330.0f;
        result.y = 0.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52c610() // 0x0052c610
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 590.0f;
        result.y = 500.0f;
        break;
    default:
        result.x = 570.0f;
        result.y = 500.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52c690() // 0x0052c690
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 85.0f;
        result.y = 85.0f;
        break;
    default:
        result.x = 95.0f;
        result.y = 85.0f;
        break;
    }
    return result;
}

float ELanguageLayout::GetValue_52c710() // 0x0052c710
{
    float result = 0.0f;
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result = 455.0f;
        break;
    default:
        result = 425.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetScale_52c760() // 0x0052c760
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 0.625f;
        result.y = 0.625f;
        break;
    default:
        result.x = 0.68f;
        result.y = 0.68f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52c7e0() // 0x0052c7e0
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 100.0f;
        result.y = 0.0f;
        break;
    default:
        result.x = 170.0f;
        result.y = 0.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52c850() // 0x0052c850
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 245.0f;
        result.y = 0.0f;
        break;
    default:
        result.x = 280.0f;
        result.y = 0.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52c8c0() // 0x0052c8c0
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 590.0f;
        result.y = 450.0f;
        break;
    default:
        result.x = 550.0f;
        result.y = 450.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52c940() // 0x0052c940
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 80.0f;
        result.y = 92.0f;
        break;
    default:
        result.x = 110.0f;
        result.y = 92.0f;
        break;
    }
    return result;
}

float ELanguageLayout::GetValue_52c9c0() // 0x0052c9c0
{
    float result = 0.0f;
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result = 455.0f;
        break;
    default:
        result = 450.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetScale_52ca10() // 0x0052ca10
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 0.625f;
        result.y = 0.625f;
        break;
    default:
        result.x = 0.7f;
        result.y = 0.7f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52ca90() // 0x0052ca90
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 75.0f;
        result.y = 0.0f;
        break;
    default:
        result.x = 170.0f;
        result.y = 0.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52cb00() // 0x0052cb00
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 260.0f;
        result.y = 0.0f;
        break;
    default:
        result.x = 270.0f;
        result.y = 0.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52cb70() // 0x0052cb70
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 405.0f;
        result.y = 0.0f;
        break;
    default:
        result.x = 400.0f;
        result.y = 0.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetScale_52ccc0() // 0x0052ccc0
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 2:
        result.x = 0.65f;
        result.y = 0.65f;
        break;
    default:
        result.x = 0.7f;
        result.y = 0.7f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52cd30() // 0x0052cd30
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 2:
        result.x = 20.0f;
        result.y = 5.0f;
        break;
    default:
        result.x = 0.0f;
        result.y = 0.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52cda0() // 0x0052cda0
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 0.0f;
        result.y = 126.0f;
        break;
    default:
        result.x = 0.0f;
        result.y = 105.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52ce10() // 0x0052ce10
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = -10.0f;
        result.y = 0.0f;
        break;
    default:
        result.x = 20.0f;
        result.y = 0.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52ce80() // 0x0052ce80
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = -20.0f;
        result.y = 0.0f;
        break;
    default:
        result.x = 5.0f;
        result.y = 0.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52cef0() // 0x0052cef0
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 300.0f;
        result.y = 0.0f;
        break;
    default:
        result.x = 320.0f;
        result.y = 0.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52cf60() // 0x0052cf60
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 450.0f;
        result.y = 434.0f;
        break;
    default:
        result.x = 490.0f;
        result.y = 434.0f;
        break;
    }
    return result;
}

Vector2 ELanguageLayout::GetPosition_52cfe0() // 0x0052cfe0
{
    Vector2 result(0.0f, 0.0f);
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result.x = 1.5f;
        result.y = 1.5f;
        break;
    default:
        result.x = 2.0f;
        result.y = 2.0f;
        break;
    }
    return result;
}

float ELanguageLayout::GetValue_52cbe0(bool extra) // 0x0052cbe0
{
    float result = 0.0f;
    switch (g_game->GetLanguage()) {
    default:
        result = 16.0f;
        break;
    }
    if (extra)
        result += 3.0;
    return result;
}

void *ELanguageLayout::GetResource_52b280() // 0x0052b280
{
    void *result = 0;
    switch (g_game->GetLanguage()) {
    case 1:
    case 2:
        result = g_game->m_83b8;
        break;
    default:
        result = g_game->m_83b4;
        break;
    }
    return result;
}

int ELanguageLayout::GetCount_52cc30() // 0x0052cc30
{
    int result = 0;
    switch (g_game->GetLanguage()) {
    case 0:
        result = 3;
        break;
    default:
        result = 2;
        break;
    }
    return result;
}

float ELanguageLayout::GetValue_52cc80() // 0x0052cc80
{
    float result = 0.0f;
    switch (g_game->GetLanguage()) {
    default:
        result = 32.0f;
        break;
    }
    return result;
}
