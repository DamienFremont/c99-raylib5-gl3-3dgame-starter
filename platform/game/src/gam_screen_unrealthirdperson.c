#include "gam_screen_unrealthirdperson.h"

#include <raylib.h>
#include <rlgl.h>
#define RLIGHTS_IMPLEMENTATION
#include <rlights.h>
#include "gam_screens.h"
#include "gam_loader_unrealthirdperson.h"
#include "eng_config.h"
#include "eng_console.h"
#include "eng_camera.h"
#include "eng_input.h"
#include "eng_control.h"
#include "eng_assets.h"
#include "eng_gameobject.h"
#include "eng_text.h"
#include "eng_tick.h"
#include "eng_lighting.h"
#include "eng_skybox.h"
#include "eng_render.h"

//---------------------------------------------------------
// Types and Structures Definition
//---------------------------------------------------------

typedef struct
{
    Camera3D camera;
    InputActions actions;
    bool showConsole;
    bool fps_counter_show;
    KeyboardLayout keyboard_layout;
} UnrealThirdPersonGameState;

typedef struct
{
    GameObject entities[LEVEL_SIZE];
} UnrealThirdPersonGameEntity;

//---------------------------------------------------------
// Local Variables Definition (local to this module)
//---------------------------------------------------------

// TODO: move to Load_LevelTree()
const float PLAYER_SPEED = 0.12f;
const float CAM_FOV = 60;
const Vector3 CAM_TRS = {0, 1, 4};
const Vector3 CAM_POS = {5, 1, 11};
const Vector3 LIGHT_TRANSFORM = {0, 9, 39};
const Color LIGHT_COLOR = {255, 255, 230, 255}; // YELLOW
const float ANIM_POSE_RATE = 25.0f;
const int ANIM_FRAMES_PER_POSE = 3;

UnrealThirdPersonGameState gameState;
UnrealThirdPersonGameEntity gameEntity;

Model skybox;
Shader light_shader = {0};
bool lighting = true;

bool postpro = false;
Shader postproShader = {0};
RenderTexture2D *postproTarget;
TickState worldTick = {0};
Controller playerController;
ModelAnimation playerAnimations[2];
int animIndex;
int animCurrentFrame;
int animAppliedIndex = -1;
double animTime;

//---------------------------------------------------------
// Local Functions Declaration
//---------------------------------------------------------

void Draw_Scene(void);
void Draw_3D_Models(GameObject* entities);
void Draw_2D(void);
void UpdatePlayerAnimation(GameObject* entities);
void UpdatePlayerCamera(void);
void UpdatePlayerPosition(InputActions *actions, GameObject* entities);
void UpdatePlayerInput(void);
void UpdatePhysics(void);
void UpdateRender(void);
void Init_PostProcess(RenderTexture2D *target, bool postprocessing_enable);
void Init_Animation(void);
void Init_Lighting(GameObject* entities, bool enable);
void ApplyModelShader(GameObject* entities, Shader shader);

//---------------------------------------------------------
// Module specific Functions Definition
//---------------------------------------------------------

void Init_UnrealThirdPerson(RenderTexture2D *target, AppConfiguration appConfig)
{
    // Init entities
    gameEntity = (UnrealThirdPersonGameEntity){0};
    Load_LevelTree(gameEntity.entities);
    Init_Lighting(gameEntity.entities, appConfig.lighting_enabled);
    // Init states
    gameState = (UnrealThirdPersonGameState){0};
    InitCamera(&gameState.camera, CAM_FOV, CAM_TRS);
    gameState.camera.position = CAM_POS;
    InitInputActions(&gameState.actions);
    gameState.showConsole = 0;
    gameState.fps_counter_show = appConfig.fps_counter_show;
    gameState.keyboard_layout = appConfig.keyboard_layout;
    
    Init_PostProcess(target, appConfig.postpro_effect_bloom);
    skybox = Load_LevelSkybox(LIGHT_COLOR, postpro);
    Init_Animation();
    // TICKS
    worldTick = InitTick(60);
    StartTick(&worldTick);
    // PLAYER
    // TODO: move to Load_LevelTree()
    playerController = (Controller){
        gameEntity.entities[0].transform.translation, // player position
        (Vector3){1, 0, 0},           // screen forward
    };
}

int Update_UnrealThirdPerson(void)
{
    // tick
    UpdatePlayerInput();
    UpdatePlayerPosition(&gameState.actions, gameEntity.entities);
    UpdatePlayerAnimation(gameEntity.entities);
    UpdatePlayerCamera();
    UpdatePhysics();
    // no tick
    UpdateRender();
    if (IsKeyPressed(KEY_TAB))
    {
        return MENU;
    }
    return GAMEPLAY;
}

void Draw_UnrealThirdPerson(const RenderTexture2D *target)
{
    // Stage 1/3 Geometry + Lighting (offscreen, read by the post-processing shader)
    if (postpro == true)
    {
        BeginTextureMode(*target);
        Draw_Scene();
        EndTextureMode();
    }
    BeginDrawing();
    {
        // Stage 2/3 PostProcessing (or the scene drawn directly, which keeps MSAA)
        if (postpro == true)
        {
            ClearBackground(BLACK);
            DrawPostProcessing(postproShader, target);
        }
        else
            Draw_Scene();
        // Stage 3/3 2D
        Draw_2D();
    }
    EndDrawing();
}

void Unload_UnrealThirdPerson(void)
{
    // skybox
    UnloadSkybox(skybox);
    // animations
    // FIXME: UnloadModelAnimations(playerAnimations, LEVEL_PLAYER_ANIMATIONS);
    UnloadModelAnimation(playerAnimations[0]);
    UnloadModelAnimation(playerAnimations[1]);
    // level
    GameObject* entities = gameEntity.entities;
    for (int i = 0; i < LEVEL_SIZE; i++)
    {
        UnloadModel(entities[i].model);
    }
    // shaders
    UnloadShader(light_shader);
    UnloadShader(postproShader);
}

void Set_UnrealThirdPerson_PostProcess(bool enable)
{
    UnloadShader(postproShader);
    Init_PostProcess(postproTarget, enable);
    // the skybox is darkened when post-processing is on
    UnloadSkybox(skybox);
    skybox = Load_LevelSkybox(LIGHT_COLOR, postpro);
}

void Set_UnrealThirdPerson_KeyboardLayout(int layout)
{
    gameState.keyboard_layout = layout;
}

void Set_UnrealThirdPerson_Lighting(bool enable)
{
    lighting = enable;
    Shader defaultShader = {rlGetShaderIdDefault(), rlGetShaderLocsDefault()};
    ApplyModelShader(gameEntity.entities, enable ? light_shader : defaultShader);
}

//---------------------------------------------------------
// Local Functions Definition
//---------------------------------------------------------

void UpdateRender(void)
{
    UpdateLighting(light_shader, gameState.camera);
}

void UpdatePlayerAnimation(GameObject* entities)
{
    ModelAnimation anim = animIndex == 0 ? playerAnimations[0] : playerAnimations[1];
    animTime += GetFrameTime();
    int frame = ((int)(animTime * ANIM_POSE_RATE) * ANIM_FRAMES_PER_POSE) % anim.frameCount;
    if (frame == animCurrentFrame && animIndex == animAppliedIndex)
        return;
    animCurrentFrame = frame;
    animAppliedIndex = animIndex;
    UpdateModelAnimation(entities[LEVEL_PLAYER_MODEL].model, anim, animCurrentFrame);
    UpdateModelAnimation(entities[LEVEL_PLAYER_SHADOW].model, anim, animCurrentFrame);
}

void UpdatePlayerCamera(void)
{
    // CameraThirdPerson_Look(&camera, playerController);
    // CameraSecondPerson_Look(&camera, playerController);
    CameraFollow_Look(&gameState.camera, playerController);
}

void UpdatePlayerPosition(InputActions *actions, GameObject* entities)
{
    int steps = ConsumeTicks(&worldTick);
    if (steps == 0)
        return;
    // Moving
    if (actions->MoveAction.State.Triggered == true)
        for (int i = 0; i < steps; i++)
            ControlTankMove(&playerController, actions->MoveAction.Value, PLAYER_SPEED, PLAYER_SPEED * 15);
    // TODO: Jumping
    // TODO: Looking
    // player
    entities[LEVEL_PLAYER_MODEL].transform.translation = (Vector3){
        playerController.position.x,
        playerController.position.y,
        playerController.position.z};
    entities[LEVEL_PLAYER_MODEL].transform.rotation = (Rotation2){
        AXIS_YAW,
        ControlTankGetRotationAngle(playerController.direction)};
    // shadow
    entities[LEVEL_PLAYER_SHADOW].transform.translation = (Vector3){
        playerController.position.x,
        playerController.position.y + 0.01f,
        playerController.position.z};
    entities[LEVEL_PLAYER_SHADOW].transform.rotation = entities[LEVEL_PLAYER_MODEL].transform.rotation;
}

void SetupPlayerInputComponent(InputActions *actions)
{
    // console
    if (actions->ConsoleAction.State.Completed == true)
    {
        gameState.showConsole = !gameState.showConsole;
        actions->ConsoleAction.State.Completed = false;
    }
}

void SetupPlayerAnimation(const InputActions *actions)
{
    animIndex = 0;
    if (actions->MoveAction.State.Triggered == true)
        animIndex = 1;
}

void UpdatePlayerInput(void)
{
    // polled every frame
    ExecuteInputActions(&gameState.actions);
    SetupPlayerInputComponent(&gameState.actions);
    SetupPlayerAnimation(&gameState.actions);
}

void UpdatePhysics(void)
{
    // TODO: https://www.raylib.com/examples/models/loader.html?name=models_box_collisions
}

void Draw_3D_Console(void)
{
    GameObject* entities = gameEntity.entities;
    for (size_t i = 0; i < LEVEL_SIZE; i++)
    {
        DrawGameObject(&entities[i]);
        DrawConsoleGameObject(&entities[i]);
    }
    DrawGrid(50, 1.0f);
    DrawConsolePlayerHitBox(&entities[0]);
    // light spot
    DrawCubeWiresV(LIGHT_TRANSFORM, (Vector3){1.0f, 1.0f, 1.0f}, YELLOW);
}

void Draw_2D(void)
{
    if (gameState.showConsole == 1)
    {
        // LogConsole(TextFormat("animationTick.current/lastUpdate: %i %i", animationTick.current, animationTick.lastUpdate));
        LogConsole(TextFormat("playerController.direction.x,y,z: %f %f %f", playerController.direction.x, playerController.direction.y, playerController.direction.z));
        DrawConsole();
    }
    else
    {
        const int LINE_HEIGHT_30 = 30;
        DrawText("Press [TAB] to toggle menu", 10, 10 + LINE_HEIGHT_30 * 0, FONT_SIZE_24, GRAY);
        DrawText(TextFormat("Use keys %s or Arrows or GamePad to move character", GetMoveKeysLabel(gameState.keyboard_layout)), 10, 10 + LINE_HEIGHT_30 * 1, FONT_SIZE_24, GRAY);
        DrawText("Press [ALT+ENTER] to toggle screen", 10, 10 + LINE_HEIGHT_30 * 3, FONT_SIZE_24, GRAY);
        DrawText("Press [F1] to toggle console", 10, 10 + LINE_HEIGHT_30 * 2, FONT_SIZE_24, GRAY);
    }
    if (gameState.fps_counter_show == true)
    {
        DrawFPS(GetScreenWidth() - 100, 15);
    }
}

void Draw_Scene(void)
{
    ClearBackground(RAYWHITE);
    // Geometry
    DrawSkybox(skybox, gameState.camera);
    // Geometry + Lighting
    if (lighting)
        BeginShaderMode(light_shader);
    Draw_3D_Models(gameEntity.entities);
    if (lighting)
        EndShaderMode();
}

void Draw_3D_Models(GameObject* entities)
{
    BeginMode3D(gameState.camera);
    {
        if (gameState.showConsole == 1)
        {
            for (size_t i = 0; i < LEVEL_SIZE; i++)
                DrawGameObject(&entities[i]);
            Draw_3D_Console();
        }
        else
            for (size_t i = 0; i < LEVEL_SIZE; i++)
                DrawGameObject(&entities[i]);
    }
    EndMode3D();
}

void Init_PostProcess(RenderTexture2D *target, bool postprocessing_enable)
{
    const char *POSTPROC_DEFAULT = "resources/shaders/glsl%i/default.fs";
    const char *POSTPROC_BLOOM = "resources/shaders/glsl%i/bloom.fs";
    const char *shaderPath = (postprocessing_enable == true) ? POSTPROC_BLOOM : POSTPROC_DEFAULT;
    // TODO: move to Load_LevelTree()
    // SOURCE: https://www.raylib.com/examples/shaders/loader.html?name=shaders_postprocessing
    postpro = postprocessing_enable;
    postproShader = LoadShaderFile(0, shaderPath);
    postproTarget = target;
}

// TODO: move to Load_LevelTree()
void Init_Animation(void)
{
    playerAnimations[0] = LoadAnimationFile("resources/animations/Idle.m3d")[0];
    playerAnimations[1] = LoadAnimationFile("resources/animations/Running.m3d")[0];
    animCurrentFrame = 0;
    animAppliedIndex = -1;
    animTime = 0.0;
}

void Init_Lighting(GameObject* entities, bool enable)
{
    // TODO: move to Load_LevelTree()
    light_shader = LoadLighting();
    /* light_point = */ CreateLight(LIGHT_POINT, LIGHT_TRANSFORM, (Vector3){0.0f, 0.0f, 0.0f}, LIGHT_COLOR, light_shader);
    if (enable)
        ApplyModelShader(entities, light_shader);
    lighting = enable;
}

void ApplyModelShader(GameObject* entities, Shader shader)
{
    // world
    for (int i = 0; i < LEVEL_SIZE; i++)
        SetModelLighting(entities[i].model, shader);
    // player
    entities[0].model.materials[1].shader = shader;
    entities[0].model.materials[2].shader = shader;
}
