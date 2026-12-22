// The fixed colors and picture parts of the engine, in the order in which the game sets
// them when it starts. The values are the original ones, the names are provisional.
#include "engine.h"
#include "angle_constants.h"

static const float g_smallNumber = 1e-5f;

// 0x007914e0 to 0x00791568
ANGLE_CONSTANTS(g_color)
float g_colorStep = 1.0f / 255.0f - g_smallNumber;
Color g_white(1.0f, 1.0f, 1.0f, 1.0f);              // 0x00791508
Color g_widgetShadowColor(0.0f, 0.0f, 0.0f, 1.0f);  // 0x0079155c, black
Color g_red(1.0f, 0.0f, 0.0f, 1.0f);                // 0x00791528
Color g_green(0.0f, 1.0f, 0.0f, 1.0f);              // 0x007914d0
Color g_blue(0.0f, 0.0f, 1.0f, 1.0f);               // 0x007914e4
Color g_yellow(1.0f, 1.0f, 0.0f, 1.0f);             // 0x00791518
Color g_magenta(1.0f, 0.0f, 1.0f, 1.0f);            // 0x0079154c
Color g_cyan(0.0f, 1.0f, 1.0f, 1.0f);               // 0x00791538

// Which part of a picture is drawn: all of it, also turned upside down or mirrored.
ERect g_wholeImage(Vector2(0.0f, 0.0f), Vector2(1.0f, 1.0f));       // 0x007915ec
ERect g_wholeTexture(Vector2(0.0f, 1.0f), Vector2(1.0f, 0.0f));     // 0x007915fc
ERect g_mirroredImage(Vector2(1.0f, 0.0f), Vector2(0.0f, 1.0f));    // 0x0079160c
ERect g_mirroredTexture(Vector2(1.0f, 1.0f), Vector2(0.0f, 0.0f));  // 0x0079161c
