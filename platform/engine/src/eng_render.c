#include "eng_render.h"

#include <raylib.h>

//---------------------------------------------------------
// Module specific Functions Definition
//---------------------------------------------------------

void DrawPostProcessing(Shader postproShader, const RenderTexture2D *target)
{
    // "size" is optional: ignored by shaders that do not declare it
    const float size[2] = {(float)target->texture.width, (float)target->texture.height};
    SetShaderValue(postproShader, GetShaderLocation(postproShader, "size"), size, SHADER_UNIFORM_VEC2);

    BeginShaderMode(postproShader);
    {
        // NOTE: render textures are vertically flipped (OpenGL), hence the negative height
        DrawTexturePro(                               //
            target->texture,                          //
            (Rectangle){                              //
                        0,                            //
                        0,                            //
                        (float)target->texture.width, //
                        (float)-target->texture.height},
            (Rectangle){0, 0, (float)GetScreenWidth(), (float)GetScreenHeight()},
            (Vector2){0, 0}, //
            0.0f,            //
            WHITE);
    }
    EndShaderMode();
}
