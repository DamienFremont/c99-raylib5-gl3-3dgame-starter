#pragma once
#include "eng_config.h"

//---------------------------------------------------------
// Types and Structures Definition
//---------------------------------------------------------

// Settings changed by the menu, to be applied by the game loop.
typedef enum
{
    MENU_CHANGE_NONE = 0,
    MENU_CHANGE_WINDOW = 1 << 0,
    MENU_CHANGE_RESOLUTION = 1 << 1,
    MENU_CHANGE_FPS = 1 << 2,
    MENU_CHANGE_MSAA = 1 << 3,
    MENU_CHANGE_POSTPRO = 1 << 4,
    MENU_CHANGE_LIGHTING = 1 << 5,
    MENU_CHANGE_KEYBOARD = 1 << 6,
} MenuChange;

//---------------------------------------------------------
// Module Functions Declaration
//---------------------------------------------------------

void Init_Menu(AppConfiguration *cfg);
int Update_Menu(void);
void Draw_Menu(void);
void Unload_Menu(void);
// Returns the MenuChange flags set since the last call, then clears them.
int Menu_TakeChanges(void);
