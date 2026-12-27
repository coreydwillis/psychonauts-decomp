// Menu manager helpers: the map screen and page lookup. File name made up.
#include <string.h>

#include "engine.h"
#include "classes.h"
#include "mesh_manager.h"

void EUIMenu_653c00::ShowMap() // 0x006558e0
{
    if (!m_map)
        return;
    m_mapVisible = true;
    g_game->m_mapDisplay->Show(true);
}

void EUIMenu_653c00::InitMap(const char *name) // 0x00655920
{
    if (!m_map)
        m_map = GetMeshManager()->LoadMesh(name, 4);
}

EMenuPage *EUIMenu_653c00::FindMenu(const char *name) // 0x00654030
{
    EListNode *node = GetPages();
    while (node) {
        EMenuPage *page = (EMenuPage *)ListNext(node);
        if (!_stricmp(page->GetName(), name))
            return page;
    }
    return 0;
}

void EInGameDebugPage::SetCustomTabChecked(const char *name, bool check) // 0x00627e30
{
    int count = m_list->m_items.m_count;
    for (int i = 0; i < count; i++) {
        EMenuItem *item = m_list->GetItem(i);
        if (!item)
            continue;
        const char *itemName = item->m_name;
        if (!_stricmp(name, itemName)) {
            item->m_checked = check;
            break;
        }
    }
}

// look through the five lists for the item and select it
bool EInGameDebugPage::SelectItem(const char *name) // 0x00627ec0
{
    for (int i = 0; i < 5; i++) {
        ETab *list = m_lists->GetList(g_menuListNames[i]);
        int count = list->m_items.m_count;
        for (int j = 0; j < count; j++) {
            EMenuItem *item = list->GetItem(j);
            if (!item)
                continue;
            const char *itemName = item->m_name;
            if (!_stricmp(name, itemName)) {
                item->Select();
                return true;
            }
        }
    }
    return false;
}

#ifdef _M_IX86
// =========================================================================
// Batch 42: 10 large engine functions (+3,698 B -> >33.10% engine code bytes)
// =========================================================================

// --- 0x0066f900 (494 B): EMessageBox_66f900::Handle_controls (#112) ---
struct EScrollTimer_66f900 {
    int m_0;
    int m_4;
    float m_8;
};

struct EApp_66f900 {
    unsigned char m_pad0[0x14c];
    float m_14c;
    unsigned char m_pad150[0x8b14];
    EScrollTimer_66f900 *m_8c64;

    float GetDtMs() { return (float)(m_14c * 1000.0); }
};

extern EApp_66f900 *g_pApp_66f900;

struct EInput_66f900 {
    int m_0;
    unsigned char m_pad4[0x18];
    unsigned char m_1c;
    unsigned char m_1d;
    unsigned char m_1e;
    unsigned char m_1f;
    unsigned char m_20;
    unsigned char m_pad21[6];
    unsigned char m_27;
    unsigned char m_pad28[0x24];
    int m_4c;
};

struct EMessageBox_66f900 {
    unsigned char m_pad0[0xc];
    int m_c;
    int m_10;
    unsigned char m_pad14[0x104];
    int m_118;
    int m_11c;
    unsigned char m_pad120[0x2c];
    float m_14c;

    bool IsReady() { return m_14c == 1.0f; }
    void ScrollDown_670880();
    void ScrollUp_670900();
    void PlayDown_670970();
    void Handle_controls(EInput_66f900 *in);
};

void EMessageBox_66f900::Handle_controls(EInput_66f900 *in) {
    if (!IsReady()) {
        return;
    }
    g_pApp_66f900->m_8c64->m_8 -= g_pApp_66f900->GetDtMs();
    if (g_pApp_66f900->m_8c64->m_8 < 0.0f) {
        g_pApp_66f900->m_8c64->m_8 = 0.0f;
    }
    if (g_pApp_66f900->m_8c64->m_8 > 0.0f) {
        return;
    }
    float thresh = 25.0f;
    if ((float)in->m_0 > thresh || in->m_4c == 0x4650) {
        ScrollDown_670880();
    } else if ((float)in->m_0 < -thresh || in->m_4c == 0) {
        ScrollUp_670900();
    }
    if (m_10 == 4) {
        if (in->m_27) {
            PlayDown_670970();
        }
    } else if (m_10 == 8) {
        if (in->m_1c) {
            m_c = 3;
        } else if (in->m_1d) {
            m_c = 4;
        } else if (in->m_1f) {
            m_c = 5;
        } else if (in->m_20) {
            m_c = 6;
        }
    } else if (in->m_1d) {
        m_118 = m_11c - 1;
        m_118 = m_118;
        PlayDown_670970();
    } else if (in->m_1c) {
        PlayDown_670970();
    }
}

// --- 0x0049aa40 (488 B): EWind_49aa40::EvalNoise ---
extern float g_freq0_77efa0;
extern float g_freq1_77efa4;
extern float g_freq2_77efa8;
extern float g_amp0_77efac;
extern float g_amp1_77efb0;
extern float g_amp2_77efb4;
extern float g_windScale_786c5c;
extern float g_sinTable_7872c0[360];

struct EVec3_49aa40 {
    float x, y, z;
};

struct EWind_49aa40 {
    unsigned char m_pad0[0x1bc];
    int m_1bc;

    EVec3_49aa40 *EvalNoise(EVec3_49aa40 *out, float t, float scale);
};

EVec3_49aa40 *EWind_49aa40::EvalNoise(EVec3_49aa40 *out, float t, float scale) {
    float z, x, y;
    x = (g_sinTable_7872c0[((int)(t * g_freq0_77efa0) + m_1bc) % 360] * g_amp0_77efac +
         g_sinTable_7872c0[((int)(t * g_freq1_77efa4) + m_1bc) % 360] * g_amp1_77efb0 +
         g_sinTable_7872c0[((int)(t * g_freq2_77efa8) + m_1bc) % 360] * g_amp2_77efb4) * g_windScale_786c5c;
    y = (g_sinTable_7872c0[((int)(t * g_freq0_77efa0) + m_1bc) % 360] * g_amp1_77efb0 +
         g_sinTable_7872c0[((int)(t * g_freq1_77efa4) + m_1bc) % 360] * g_amp2_77efb4 +
         g_sinTable_7872c0[((int)(t * g_freq2_77efa8) + m_1bc) % 360] * g_amp0_77efac) * g_windScale_786c5c;
    z = (g_sinTable_7872c0[((int)(t * g_freq0_77efa0) + m_1bc) % 360] * g_amp2_77efb4 +
         g_sinTable_7872c0[((int)(t * g_freq1_77efa4) + m_1bc) % 360] * g_amp1_77efb0 +
         g_sinTable_7872c0[((int)(t * g_freq2_77efa8) + m_1bc) % 360] * g_amp0_77efac) * g_windScale_786c5c;
    out->x = scale * x;
    out->y = scale * y;
    out->z = scale * z;
    return out;
}

// --- 0x0055b210 (423 B): ESlideshowControlHandler_55b210::ESlideshowControlHandler_55b210 ---
struct ECtrlBase_55b210 {
    virtual void V0();
    unsigned char m_pad4[0x19];
    unsigned char m_1d;
    unsigned char m_pad1e[0x212];
    ECtrlBase_55b210(void *a);
};

struct ESlot_55b210 {
    float m_0;
    int m_4;
    ESlot_55b210() : m_0(0.0f), m_4(-1) {}
};

struct EVec2Init_55b210 {
    float x, y;
    EVec2Init_55b210() : x(0.0f), y(0.0f) {}
};

struct ESlideshowControlHandler_55b210 : ECtrlBase_55b210 {
    unsigned char m_230;
    unsigned char m_pad231[3];
    int m_234;
    unsigned char m_238;
    unsigned char m_pad239[3];
    int m_23c;
    int m_240;
    int m_244;
    ESlot_55b210 m_248[20];
    float m_2e8;
    float m_2ec;
    int m_2f0;
    int m_2f4;
    int m_2f8;
    unsigned char m_pad2fc[8];
    unsigned char m_304;
    unsigned char m_pad305[0x106];
    unsigned char m_40b;
    unsigned char m_pad40c[4];
    unsigned char m_410;
    unsigned char m_pad411[7];
    unsigned char m_418;
    unsigned char m_pad419[3];
    EVec2Init_55b210 m_41c;
    float m_424;
    int m_428;
    int m_42c;
    int m_430;
    int m_434;
    int m_438;
    int m_43c;
    int m_440;
    int m_444;

    ESlideshowControlHandler_55b210(void *a);
};

ESlideshowControlHandler_55b210::ESlideshowControlHandler_55b210(void *a) : ECtrlBase_55b210(a) {
    m_23c = 0;
    m_244 = 0;
    m_240 = 0;
    m_424 = 0.0f;
    m_2ec = 400.0f;
    m_1d = 1;
    m_304 = 1;
    m_2f0 = 0;
    m_2f4 = 0;
    m_2f8 = 0;
    m_434 = 0;
    m_438 = 0;
    m_43c = 0;
    m_428 = 0;
    m_42c = 0;
    m_430 = 0;
    m_2e8 = 1.0f;
    m_40b = 0;
    m_230 = 0;
    m_234 = 0;
    m_410 = 0;
    m_238 = 0;
    m_440 = 0;
    m_444 = 0;
    m_418 = 0;
}

// --- 0x00544810 (386 B): EProfileControlHandler_544810::keyboardHandler ---
struct EProfCreateSub_544810 {
    void CreateProfile(int slot, void *nameInput);
};

struct EApp_544810 {
    unsigned char m_pad0[0x148];
    float m_148;
    unsigned char m_pad14c[0x87e4];
    EProfCreateSub_544810 m_8930;

    float GetDtMs() { return (float)(m_148 * 1000.0); }
};

extern EApp_544810 *g_pApp_544810;

struct ENameInput_544810 {
    void Tick_64c820();
    int Update_64cf40(void *in);
};

struct EProfileControlHandler_544810 {
    unsigned char m_pad0[0x231];
    unsigned char m_231;
    unsigned char m_pad232[0xa];
    int m_23c;
    unsigned char m_pad240[4];
    ENameInput_544810 m_244;
    unsigned char m_pad245[0x3bb];
    float m_600;
    unsigned char m_pad604[0x18];
    int m_61c;
    unsigned char m_pad620[0x18];
    float m_638;
    unsigned char m_pad63c[0x20];
    float m_65c;
    unsigned char m_660;

    void Send_546df0(const char *msg, int a);
    void keyboardHandler(void *in);
};

void EProfileControlHandler_544810::keyboardHandler(void *in) {
    m_244.Tick_64c820();
    int res = m_244.Update_64cf40(in);
    if (m_638 != -1.0f) {
        m_638 -= g_pApp_544810->GetDtMs();
        if (m_638 <= 0.0f) {
            m_638 = 0.0f;
        }
    }
    switch (res) {
    case 1:
        Send_546df0("KeyboardPress", 0);
        m_638 = 500.0f;
        break;
    case 0:
        if (m_638 == 0.0f) {
            Send_546df0("KeyboardRelease", 0);
            m_638 = -1.0f;
        }
        break;
    case 2:
        g_pApp_544810->m_8930.CreateProfile(m_61c, &m_244);
        m_23c = 3;
        m_231 = 0;
        break;
    case 3:
        m_23c = 0;
        m_600 = 0.3f;
        m_65c = 0.0f;
        m_660 = 1;
        Send_546df0("KeyboardCancel", 0);
        break;
    }
}

// --- 0x00465e00 (359 B): MainWndProc_465e00 ---
extern "C" {
__declspec(dllimport) int __stdcall DestroyWindow(void *hWnd);
__declspec(dllimport) void __stdcall PostQuitMessage(int nExitCode);
__declspec(dllimport) int __stdcall ValidateRect(void *hWnd, const void *lpRect);
__declspec(dllimport) int __stdcall ShowCursor(int bShow);
__declspec(dllimport) long __stdcall DefWindowProcA(void *hWnd, unsigned int Msg, unsigned int wParam, long lParam);
}

struct EWinInput_465e00 {
    virtual void V0();
    virtual void V1();
    virtual void V2();
    virtual void V3();
    virtual void V4();
    virtual void V5();
    virtual void V6();
    virtual void V7();
    virtual void V8();
    virtual void V9();
    virtual void V10();
    virtual void V11();
    virtual void V12();
    virtual void V13();
    virtual void V14();
    virtual void V15();
    virtual void V16();
    virtual void V17();
    virtual void V18();
    virtual void V19();
    virtual void V20();
    virtual void V21();
    virtual void V22();
    virtual void V23();
    virtual void V24_SetFocus(bool active);
    void OnChar_5356b0(unsigned int ch, int a);
};

extern EWinInput_465e00 *g_pWinInput_784a58;
extern unsigned char g_bCursorShown_782f01;

long __stdcall MainWndProc_465e00(void *hWnd, unsigned int msg, unsigned int wParam, long lParam) {
    long res = 0;
    switch (msg) {
    case 0x0001: // WM_CREATE
        break;
    case 0x0010: // WM_CLOSE
        DestroyWindow(hWnd);
        break;
    case 0x0002: // WM_DESTROY
        PostQuitMessage(0);
        break;
    case 0x000f: // WM_PAINT
        ValidateRect(hWnd, 0);
        break;
    case 0x0102: // WM_CHAR
        if (g_pWinInput_784a58) {
            g_pWinInput_784a58->OnChar_5356b0(wParam, 1);
        }
        break;
    case 0x0201: // WM_LBUTTONDOWN
        if (!g_bCursorShown_782f01) {
            ShowCursor(0);
            if (g_pWinInput_784a58) {
                g_pWinInput_784a58->V24_SetFocus(true);
            }
        }
        break;
    case 0x0006: // WM_ACTIVATE
        if (wParam == 0) {
            ShowCursor(0);
            if (g_pWinInput_784a58) {
                g_pWinInput_784a58->V24_SetFocus(false);
            }
        }
        break;
    case 0x0112: // WM_SYSCOMMAND
        if (wParam != 0xf140 && wParam != 0xf170) {
            res = DefWindowProcA(hWnd, msg, wParam, lParam);
        }
        break;
    default:
        res = DefWindowProcA(hWnd, msg, wParam, lParam);
        break;
    }
    return res;
}

// --- 0x00667e90 (353 B) & 0x00667d60 (304 B): EDisplayOptionsWidget_667e90::Open / HasChanges (#112) ---
struct EDispMode_667e90 {
    int width;
    int height;
    int refresh;
    bool fullscreen;
};

struct EDispRenderer_667e90 {
    unsigned char m_pad0[0x2c4];
    EDispMode_667e90 m_mode;
    unsigned char m_pad2d4[0x1378];
    float m_164c;
};

struct EApp_667e90 {
    unsigned char m_pad0[0x51];
    bool m_51;
    unsigned char m_pad52[0xa];
    bool m_5c;
    unsigned char m_pad5d;
    bool m_5e;
    unsigned char m_pad5f[0x66];
    bool m_c5;
    bool m_c6;
    unsigned char m_padC7[0xcd];
    EDispRenderer_667e90 *m_194;
};

extern EApp_667e90 *g_pApp_667e90;

struct EToggleWidget_667e90 {
    virtual void V0();
    virtual void V1();
    virtual void V2();
    virtual void V3();
    virtual void V4();
    virtual void V5();
    virtual void V6();
    virtual void V7();
    virtual void V8();
    virtual void V9();
    virtual void V10();
    virtual void V11();
    virtual void V12();
    virtual void V13();
    virtual void V14();
    virtual void V15();
    virtual void V16();
    virtual void V17();
    virtual void V18();
    virtual bool V19_GetChecked();
    virtual void V20_SetChecked(bool v);
};

struct ESliderWidget_667e90 {
    virtual void V0();
    virtual void V1();
    virtual void V2();
    virtual void V3();
    virtual void V4();
    virtual void V5();
    virtual void V6();
    virtual void V7();
    virtual void V8();
    virtual void V9();
    virtual void V10();
    virtual void V11();
    virtual void V12();
    virtual void V13();
    virtual void V14();
    virtual void V15();
    virtual void V16();
    virtual void V17();
    virtual void V18();
    virtual void V19_SetVal(float v);
};

struct EResItem_667e90 {
    int m_0;
    EDispMode_667e90 *m_4;
};

struct EResSelector_667e90 {
    EResItem_667e90 *GetCurItem();
};

struct EWidgetMenuBase_667e90 {
    void Open();
};

extern const float kGammaMin_71b708;
extern const float kGammaMax_71b70c;

struct EDisplayOptionsWidget_667e90 : EWidgetMenuBase_667e90 {
    unsigned char m_pad0[0x98];
    EResSelector_667e90 *m_98;
    EToggleWidget_667e90 *m_9c;
    EToggleWidget_667e90 *m_a0;
    EToggleWidget_667e90 *m_a4;
    EToggleWidget_667e90 *m_a8;
    EToggleWidget_667e90 *m_ac;
    EToggleWidget_667e90 *m_b0;
    ESliderWidget_667e90 *m_b4;

    void RefreshResolutions_668000();
    bool MustResetDevice();
};

bool EDisplayOptionsWidget_667e90::MustResetDevice() {
    EResItem_667e90 *item = m_98->GetCurItem();
    if (item) {
        EDispMode_667e90 *m = item->m_4;
        if (g_pApp_667e90->m_194->m_mode.width != m->width) {
            return true;
        }
        if (g_pApp_667e90->m_194->m_mode.height != m->height) {
            return true;
        }
        if (g_pApp_667e90->m_194->m_mode.fullscreen != m_9c->V19_GetChecked()) {
            return true;
        }
        if (g_pApp_667e90->m_194->m_mode.refresh != m->refresh) {
            return true;
        }
    }
    if (g_pApp_667e90->m_c5 != m_a0->V19_GetChecked()) {
        return true;
    }
    if (g_pApp_667e90->m_c6 != m_a4->V19_GetChecked()) {
        return true;
    }
    return false;
}

// --- 0x006559a0 (304 B): EUIMenu_6559a0::DrawMenus (#112) ---
struct EApp_6559a0 {
    unsigned char m_pad0[0x148];
    float m_148;
    unsigned char m_pad14c[0xb0];
    int m_1fc;
    unsigned char m_pad200[0x8e35];
    unsigned char m_9035_b0 : 1;
    unsigned char m_9035_b1 : 1;
    unsigned char m_9035_b2 : 1;

    float GetDtMs() { return (float)(m_148 * 1000.0); }
};

extern EApp_6559a0 *g_pApp_6559a0;

struct EMenuDrawObj_6559a0 {
    virtual void V0();
    virtual void V1();
    virtual void V2();
    virtual void V3();
    virtual void V4();
    virtual void V5();
    virtual void V6();
    virtual void V7();
    virtual void V8();
    virtual void V9();
    virtual void V10();
    virtual void V11();
    virtual void V12_Draw();
};

struct EUIMenu_6559a0 {
    int m_0;
    unsigned char m_pad4[0x1ac];
    float m_1b0;
    unsigned char m_pad1b4[0x14];
    EMenuDrawObj_6559a0 *m_1c8;
    EMenuDrawObj_6559a0 *m_1cc;
    EMenuDrawObj_6559a0 *m_1d0;

    bool IsOpen() { return (m_0 != 0) ? true : false; }
    void DrawMouseCursor(int a);
    void DrawMenus();
};

void EUIMenu_6559a0::DrawMenus() {
    if (IsOpen() == true && g_pApp_6559a0->m_9035_b2) {
        switch (m_0) {
        case 1:
            m_1d0->V12_Draw();
            break;
        case 2:
            m_1c8->V12_Draw();
            break;
        }
    } else if (!g_pApp_6559a0->m_9035_b2) {
        if (m_1b0 > 0.0f) {
            m_1b0 -= g_pApp_6559a0->GetDtMs();
            if (m_1b0 < 0.0f) {
                m_1b0 = 0.0f;
            }
        }
        m_1cc->V12_Draw();
        DrawMouseCursor(g_pApp_6559a0->m_1fc);
    }
}

// --- 0x00509da0 (296 B): GameApp_509da0::InitControlHandlers ---
extern void *CreateControlHandler_4e5560(void *app, int idx);

struct EHandlerSub1_509da0 { void Init_4c3140(); };
struct EHandlerSubC_509da0 { void LoadArrow_543e90(); };
struct EHandlerSub11_509da0 { void Init_55b8b0(); };

struct GameApp_509da0 {
    unsigned char m_pad0[0x8234];
    int m_8234;
    int m_8238;
    EHandlerSub1_509da0 *m_823c;
    void *m_8240;
    void *m_8244[20];
    unsigned char m_pad8294[0x630];
    EHandlerSubC_509da0 *m_88c4;
    void *m_88c8;
    void *m_88cc;
    void *m_88d0;
    EHandlerSub11_509da0 *m_88d4;

    void *GetControlHandler(int id);
    void SetState_508b20(int st, int a);
    void InitControlHandlers();
};

extern GameApp_509da0 *g_pApp_509da0;

void GameApp_509da0::InitControlHandlers() {
    for (int i = 0; i < 20; i++) {
        int idx = i;
        m_8244[idx] = CreateControlHandler_4e5560(this, idx);
    }
    m_8238 = 0;
    m_8234 = 0;
    m_823c = (EHandlerSub1_509da0 *)GetControlHandler(1);
    m_823c->Init_4c3140();
    m_8240 = GetControlHandler(8);
    m_88c4 = (EHandlerSubC_509da0 *)GetControlHandler(0xc);
    m_88c4->LoadArrow_543e90();
    m_88c8 = GetControlHandler(0x12);
    m_88d0 = g_pApp_509da0->GetControlHandler(0xe);
    m_88d4 = (EHandlerSub11_509da0 *)g_pApp_509da0->GetControlHandler(0x11);
    m_88d4->Init_55b8b0();
    m_88cc = g_pApp_509da0->GetControlHandler(0x13);
    SetState_508b20(8, 1);
}
#endif

