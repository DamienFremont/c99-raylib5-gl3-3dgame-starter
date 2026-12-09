#include "gam_screen_menu.h"

#include <raylib.h>
#include "gam_screens.h"
#include "eng_screen.h"
#include "eng_input.h"
#include "eng_text.h"

//---------------------------------------------------------
// Types and Structures Definition
//---------------------------------------------------------

typedef enum
{
    SECTION_DISPLAY = 0,
    SECTION_GRAPHICS,
    SECTION_CONTROLS,
    SECTION_COUNT
} MenuSection;

typedef enum
{
    OPTION_WINDOW_MODE = 0,
    OPTION_RESOLUTION,
    OPTION_FRAME_LIMIT,
    OPTION_ANTIALIASING,
    OPTION_POSTPROCESS,
    OPTION_LIGHTING,
    OPTION_KEYBOARD_LAYOUT,
    OPTION_CONTROL_SCHEME,
    OPTION_COUNT
} MenuOptionId;

typedef struct
{
    const char *label;
    const char *note; // shown right of the value, or NULL
    MenuSection section;
    const char *const *values;
    int count;
    int change; // MenuChange flag raised when the value changes
} MenuOption;

typedef struct
{
    int y;
    Rectangle left;
    Rectangle right;
} MenuRowLayout;

//---------------------------------------------------------
// Local Variables Definition (local to this module)
//---------------------------------------------------------

static const char *const SECTION_TITLES[SECTION_COUNT] = {"DISPLAY", "GRAPHICS", "CONTROLS"};

static const char *const VALUES_WINDOW[] = {"Windowed", "Fullscreen"};
static const char *const VALUES_RESOLUTION[] = {"854 x 480", "1280 x 720", "1920 x 1080", "2560 x 1440", "1280 x 800", "Native"};
static const int RESOLUTIONS[] = {SD, HD, FHD, QHD, STEAMDECK, NATIVE};
static const char *const VALUES_FPS[] = {"30", "60", "120", "144", "Unlimited"};
static const int FPS_LIMITS[] = {30, 60, 120, 144, 0};
static const char *const VALUES_MSAA[] = {"Off", "MSAA 4X"};
static const char *const VALUES_POSTPRO[] = {"None", "Bloom"};
static const char *const VALUES_ONOFF[] = {"Off", "On"};
static const char *const VALUES_KEYBOARD[] = {"QWERTY", "AZERTY"};
static const char *const VALUES_SCHEME[] = {"Tank"};

#define COUNT_OF(array) ((int)(sizeof(array) / sizeof((array)[0])))

static const MenuOption OPTIONS[OPTION_COUNT] = {
    {"Window Mode:", NULL, SECTION_DISPLAY, VALUES_WINDOW, COUNT_OF(VALUES_WINDOW), MENU_CHANGE_WINDOW},
    {"Resolution:", NULL, SECTION_DISPLAY, VALUES_RESOLUTION, COUNT_OF(VALUES_RESOLUTION), MENU_CHANGE_RESOLUTION},
    {"Frame limit:", NULL, SECTION_DISPLAY, VALUES_FPS, COUNT_OF(VALUES_FPS), MENU_CHANGE_FPS},
    {"AntiAliasing:", "* Requires restart", SECTION_GRAPHICS, VALUES_MSAA, COUNT_OF(VALUES_MSAA), MENU_CHANGE_MSAA},
    {"Postprocess:", "* Bloom breaks MSAA (no Anti-Aliasing)", SECTION_GRAPHICS, VALUES_POSTPRO, COUNT_OF(VALUES_POSTPRO), MENU_CHANGE_POSTPRO},
    {"Lighting:", "* Lighting breaks textures (darker)", SECTION_GRAPHICS, VALUES_ONOFF, COUNT_OF(VALUES_ONOFF), MENU_CHANGE_LIGHTING},
    {"Keyboard Layout:", NULL, SECTION_CONTROLS, VALUES_KEYBOARD, COUNT_OF(VALUES_KEYBOARD), MENU_CHANGE_KEYBOARD},
    {"Control Scheme:", NULL, SECTION_CONTROLS, VALUES_SCHEME, COUNT_OF(VALUES_SCHEME), MENU_CHANGE_NONE},
};

// layout (pixels)
static const int COL_SECTION = 75;
static const int COL_LABEL = 120;
static const int COL_BUTTON_LEFT = 400;
static const int COL_VALUE = 470;
static const int COL_BUTTON_RIGHT = 630;
static const int COL_NOTE = 700;
static const int BUTTON_WIDTH = 30;
static const int LINE_HEIGHT_MAX = 60;
static const int TITLE_HEIGHT = 60;

static AppConfiguration *config = NULL;
static int selected = 0;
static int pendingChanges = MENU_CHANGE_NONE;

//---------------------------------------------------------
// Local Functions Declaration
//---------------------------------------------------------

static int FindIndex(const int *values, int count, int value);
static int GetOptionIndex(MenuOptionId id);
static void SetOptionIndex(MenuOptionId id, int index);
static void StepOption(MenuOptionId id, int step);
static int GetLineHeight(void);
static MenuRowLayout GetRowLayout(MenuOptionId id);
static int GetSectionY(MenuSection section);
static void Draw_Button(const char *text, Rectangle rec, bool enabled);

//---------------------------------------------------------
// Module specific Functions Definition
//---------------------------------------------------------

void Init_Menu(AppConfiguration *cfg)
{
    config = cfg;
    selected = 0;
    pendingChanges = MENU_CHANGE_NONE;
}

int Update_Menu(void)
{
    // keyboard / gamepad: pick a row, change its value
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W) || IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_FACE_UP))
        selected = (selected + OPTION_COUNT - 1) % OPTION_COUNT;
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S) || IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_FACE_DOWN))
        selected = (selected + 1) % OPTION_COUNT;
    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A) || IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_FACE_LEFT))
        StepOption(selected, -1);
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D) || IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_FACE_RIGHT))
        StepOption(selected, +1);

    // mouse: click on < >
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
    {
        Vector2 mouse = GetMousePosition();
        for (int i = 0; i < OPTION_COUNT; i++)
        {
            MenuRowLayout row = GetRowLayout(i);
            if (CheckCollisionPointRec(mouse, row.left))
            {
                selected = i;
                StepOption(i, -1);
            }
            else if (CheckCollisionPointRec(mouse, row.right))
            {
                selected = i;
                StepOption(i, +1);
            }
        }
    }

    // quit
    if (IsKeyPressed(KEY_TAB))
        return GAMEPLAY;
    return MENU;
}

void Draw_Menu(void)
{
    BeginDrawing();
    {
        ClearBackground(RAYWHITE);

        DrawText("Press [TAB] to toggle menu", 10, 10, FONT_SIZE_24, GRAY);
        const char *title = "SETTINGS";
        DrawText(title, (GetScreenWidth() - MeasureText(title, FONT_SIZE_48)) / 2, 0, FONT_SIZE_48, GRAY);

        for (int s = 0; s < SECTION_COUNT; s++)
            DrawText(SECTION_TITLES[s], COL_SECTION, GetSectionY(s), FONT_SIZE_24, GRAY);

        for (int i = 0; i < OPTION_COUNT; i++)
        {
            const MenuOption *option = &OPTIONS[i];
            MenuRowLayout row = GetRowLayout(i);
            bool changeable = option->count > 1;
            if (i == selected)
                DrawRectangle(COL_LABEL - 10, (int)row.left.y - 4,
                              COL_BUTTON_RIGHT + BUTTON_WIDTH + 10 - (COL_LABEL - 10), (int)row.left.height + 8,
                              Fade(SKYBLUE, 0.25f));
            DrawText(option->label, COL_LABEL, row.y, FONT_SIZE_24, (i == selected) ? DARKGRAY : GRAY);
            Draw_Button("<", row.left, changeable);
            DrawText(option->values[GetOptionIndex(i)], COL_VALUE, row.y, FONT_SIZE_24, GRAY);
            Draw_Button(">", row.right, changeable);
            if (option->note != NULL)
                DrawText(option->note, COL_NOTE, row.y, FONT_SIZE_24, GRAY);
        }
    }
    EndDrawing();
}

void Unload_Menu(void)
{
    config = NULL;
}

int Menu_TakeChanges(void)
{
    int changes = pendingChanges;
    pendingChanges = MENU_CHANGE_NONE;
    return changes;
}

//---------------------------------------------------------
// Local Functions Definition
//---------------------------------------------------------

static int FindIndex(const int *values, int count, int value)
{
    for (int i = 0; i < count; i++)
        if (values[i] == value)
            return i;
    return 0;
}

// Read the option's current value from the configuration, so the menu
// also reflects changes made elsewhere (e.g. ALT+ENTER).
static int GetOptionIndex(MenuOptionId id)
{
    switch (id)
    {
    case OPTION_WINDOW_MODE:
        return config->screen_windowed ? 0 : 1;
    case OPTION_RESOLUTION:
        return FindIndex(RESOLUTIONS, COUNT_OF(RESOLUTIONS), config->screen_resolution);
    case OPTION_FRAME_LIMIT:
        return FindIndex(FPS_LIMITS, COUNT_OF(FPS_LIMITS), config->fps_limit);
    case OPTION_ANTIALIASING:
        return config->postpro_antialias_msaa ? 1 : 0;
    case OPTION_POSTPROCESS:
        return config->postpro_effect_bloom ? 1 : 0;
    case OPTION_LIGHTING:
        return config->lighting_enabled ? 1 : 0;
    case OPTION_KEYBOARD_LAYOUT:
        return (config->keyboard_layout == KEYBOARD_AZERTY) ? 1 : 0;
    default:
        return 0;
    }
}

static void SetOptionIndex(MenuOptionId id, int index)
{
    switch (id)
    {
    case OPTION_WINDOW_MODE:
        config->screen_windowed = (index == 0);
        break;
    case OPTION_RESOLUTION:
        config->screen_resolution = RESOLUTIONS[index];
        break;
    case OPTION_FRAME_LIMIT:
        config->fps_limit = FPS_LIMITS[index];
        break;
    case OPTION_ANTIALIASING:
        config->postpro_antialias_msaa = (index == 1);
        break;
    case OPTION_POSTPROCESS:
        config->postpro_effect_bloom = (index == 1);
        break;
    case OPTION_LIGHTING:
        config->lighting_enabled = (index == 1);
        break;
    case OPTION_KEYBOARD_LAYOUT:
        config->keyboard_layout = (index == 1) ? KEYBOARD_AZERTY : KEYBOARD_QWERTY;
        break;
    default:
        break;
    }
}

static void StepOption(MenuOptionId id, int step)
{
    const MenuOption *option = &OPTIONS[id];
    if (option->count <= 1)
        return;
    int index = (GetOptionIndex(id) + step + option->count) % option->count;
    SetOptionIndex(id, index);
    pendingChanges |= option->change;
}

// Shrinks rows so that all of them fit on small resolutions.
static int GetLineHeight(void)
{
    const int lines = SECTION_COUNT + OPTION_COUNT + 1; // + bottom margin
    int lineHeight = (GetScreenHeight() - TITLE_HEIGHT) / lines;
    return (lineHeight < LINE_HEIGHT_MAX) ? lineHeight : LINE_HEIGHT_MAX;
}

// Options are sorted by section: one line per option plus one per section header.
static int GetSectionY(MenuSection section)
{
    int firstOption = 0;
    while (firstOption < OPTION_COUNT && OPTIONS[firstOption].section < section)
        firstOption++;
    return TITLE_HEIGHT + (firstOption + section) * GetLineHeight();
}

static MenuRowLayout GetRowLayout(MenuOptionId id)
{
    const int lineHeight = GetLineHeight();
    const int y = TITLE_HEIGHT + (id + OPTIONS[id].section + 1) * lineHeight;
    const float buttonHeight = (float)((lineHeight < 44) ? lineHeight - 4 : 40);
    const float buttonY = (float)y + (FONT_SIZE_24 - buttonHeight) / 2 + 4;
    return (MenuRowLayout){
        y,
        (Rectangle){(float)COL_BUTTON_LEFT, buttonY, (float)BUTTON_WIDTH, buttonHeight},
        (Rectangle){(float)COL_BUTTON_RIGHT, buttonY, (float)BUTTON_WIDTH, buttonHeight}};
}

static void Draw_Button(const char *text, Rectangle rec, bool enabled)
{
    bool hover = enabled && CheckCollisionPointRec(GetMousePosition(), rec);
    bool pressed = hover && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    Color backColor = pressed ? SKYBLUE : (hover ? Fade(SKYBLUE, 0.5f) : LIGHTGRAY);
    Color textColor = enabled ? (pressed ? WHITE : BLACK) : GRAY;
    DrawRectangleRec(rec, enabled ? backColor : Fade(LIGHTGRAY, 0.5f));
    int textX = (int)(rec.x + (rec.width - (float)MeasureText(text, FONT_SIZE_24)) / 2);
    int textY = (int)(rec.y + (rec.height - FONT_SIZE_24) / 2);
    DrawText(text, textX, textY, FONT_SIZE_24, textColor);
}
