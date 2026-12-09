#include <raylib.h>
#include <time.h>
#include <stdbool.h>
#include "eng_config.h"
#include "eng_input.h"
#include "eng_gameobject.h"

#pragma once

//---------------------------------------------------------
// Module Functions Declaration
//---------------------------------------------------------

void Init_UnrealThirdPerson(RenderTexture2D *target, AppConfiguration appConfig);
int Update_UnrealThirdPerson();
void Draw_UnrealThirdPerson(const RenderTexture2D *target);
void Unload_UnrealThirdPerson();
void Set_UnrealThirdPerson_PostProcess(bool enable);
void Set_UnrealThirdPerson_Lighting(bool enable);
void Set_UnrealThirdPerson_KeyboardLayout(int layout);
