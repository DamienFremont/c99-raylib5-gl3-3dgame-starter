#pragma once
#include <raylib.h>

//---------------------------------------------------------
// Types and Structures Definition
//---------------------------------------------------------

// Keys are read by physical position (US names), so only the labels shown
// to the player depend on the layout.
typedef enum KeyboardLayout
{
    KEYBOARD_QWERTY = 0,
    KEYBOARD_AZERTY = 1,
} KeyboardLayout;

typedef struct InputActionState
{
    bool Started;
    bool Completed;
    bool Triggered;
} InputActionState;

typedef struct InputActionValue
{
    bool Button;
    float Axis1D;
    Vector2 Axis2D;
} InputActionValue;

typedef struct InputAction
{
    InputActionState State;
    InputActionValue Value;
} InputAction;

typedef struct InputActions
{
    InputAction ConsoleAction;
    InputAction MoveAction;
} InputActions;

//---------------------------------------------------------
// Module Functions Declaration
//---------------------------------------------------------

void InitInputActions(InputActions *actions);
void ExecuteInputActions(InputActions *actions);
const char *GetMoveKeysLabel(KeyboardLayout layout);
