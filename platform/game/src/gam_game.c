#include "gam_game.h"

// SOURCE: https://github.com/raysan5/raylib-game-template

#include <raylib.h>
#include "gam_screens.h"
#include "eng_screen.h"
#include "eng_console.h"
#include "eng_assets.h"

static const int SCREEN_START = GAMEPLAY;
static const int WINDOWED = 1;

//---------------------------------------------------------
// Local Functions Declaration
//---------------------------------------------------------

int UpdateScreen(int screen);
void DrawScreen(int screen, const RenderTexture2D *target);

void UpdateVideoMode(AppConfiguration *cfg);
void ApplySettings(AppConfiguration *cfg, int changes);

RenderTexture2D InitRenderTarget(int w, int h, int txt);
void InitRenderResolution(int w, int h, int txt);

//-----------------------------------------------------------
// Program main entry point
//-----------------------------------------------------------

RenderTexture2D target;

int main(AppConfiguration cfg)
{
	LogConsole("Hello Console!");

	// Initialization
	//-------------------------------------------------------------
	InitAssets(cfg.res_path, cfg.glsl_version);

	// Set configuration flags for window creation
	if (cfg.postpro_antialias_msaa == true)
		SetConfigFlags(FLAG_MSAA_4X_HINT); // Enable Multi Sampling Anti Aliasing 4x (if available)
	SetTargetFPS(cfg.fps_limit);
	// window / fullscreen
	cfg.screen_height = GetScreenHeightByResolutionType(cfg.screen_resolution);
	cfg.screen_width = GetScreenWidthByResolutionTYpe(cfg.screen_resolution);
	InitWindow(cfg.screen_width, cfg.screen_height, cfg.appName);
	InitRenderResolution(cfg.screen_width, cfg.screen_height, cfg.postpro_texturefilter);
	if (cfg.screen_windowed == false && IsWindowFullscreen() == false)
		ToggleFullscreen();

	// Levels
	int currentScreen = SCREEN_START;
	InitLauncher();
	Init_UnrealThirdPerson(&target, cfg);
	Init_Menu(&cfg);

	//-------------------------------------------------------------

	// Main game loop
	while (!WindowShouldClose()) // Detect window close button or ESC key
	{
		// common
		UpdateVideoMode(&cfg);
		// game
		currentScreen = UpdateScreen(currentScreen);
		ApplySettings(&cfg, Menu_TakeChanges());
		DrawScreen(currentScreen, &target);
	}

	// De-Initialization
	//-------------------------------------------------------------
	// Levels
	Unload_UnrealThirdPerson();
	UnloadLauncher();
	Unload_Menu();
	// target
	UnloadRenderTexture(target);

	CloseWindow(); // Close window and OpenGL context
	//-------------------------------------------------------------

	return 0;
}

int UpdateScreen(int currentScreen)
{
	switch (currentScreen)
	{
	case LOGO:
		currentScreen = UpdateLauncher();
		break;
	case GAMEPLAY:
		currentScreen = Update_UnrealThirdPerson();
		break;
	case MENU:
		currentScreen = Update_Menu();
		break;
	default:
		break;
	}
	return currentScreen;
}

void DrawScreen(int currentScreen, const RenderTexture2D *target)
{
	switch (currentScreen)
	{
	case LOGO:
		DrawLauncher();
		break;
	case GAMEPLAY:
		Draw_UnrealThirdPerson(target);
		break;
	case MENU:
		Draw_Menu();
		break;
	default:
		break;
	}
}

RenderTexture2D InitRenderTarget(int screen_width, int screen_height, int postpro_texturefilter)
{
	RenderTexture2D target = LoadRenderTexture(screen_width, screen_height);
	SetTextureFilter(target.texture, postpro_texturefilter);
	SetTextureWrap(target.texture, TEXTURE_WRAP_CLAMP); // blur must not sample the opposite edge
	return target;
}

// source: https://gist.github.com/JeffM2501/6e4630a0e34c0c7dddf066f7192e342d
void UpdateVideoMode(AppConfiguration *cfg)
{
	if (IsKeyPressed(KEY_ENTER) && (IsKeyDown(KEY_LEFT_ALT) || IsKeyDown(KEY_RIGHT_ALT)))
	{
		cfg->screen_windowed = !cfg->screen_windowed;
		ApplySettings(cfg, MENU_CHANGE_WINDOW);
	}
}

// Applies the settings changed in cfg (MenuChange flags).
void ApplySettings(AppConfiguration *cfg, int changes)
{
	if (changes & MENU_CHANGE_RESOLUTION)
	{
		cfg->screen_width = GetScreenWidthByResolutionTYpe(cfg->screen_resolution);
		cfg->screen_height = GetScreenHeightByResolutionType(cfg->screen_resolution);
		InitRenderResolution(cfg->screen_width, cfg->screen_height, cfg->postpro_texturefilter);
	}
	if (changes & MENU_CHANGE_WINDOW)
	{
		if (cfg->screen_windowed == IsWindowFullscreen())
		{
			InitRenderResolution(cfg->screen_width, cfg->screen_height, cfg->postpro_texturefilter);
			ToggleFullscreen();
		}
	}
	if (changes & MENU_CHANGE_FPS)
		SetTargetFPS(cfg->fps_limit);
	// MENU_CHANGE_MSAA: FLAG_MSAA_4X_HINT only applies before InitWindow (restart)
	if (changes & MENU_CHANGE_POSTPRO)
		Set_UnrealThirdPerson_PostProcess(cfg->postpro_effect_bloom);
	if (changes & MENU_CHANGE_LIGHTING)
		Set_UnrealThirdPerson_Lighting(cfg->lighting_enabled);
	if (changes & MENU_CHANGE_KEYBOARD)
		Set_UnrealThirdPerson_KeyboardLayout(cfg->keyboard_layout);
}

void InitRenderResolution(int screen_width, int screen_height, int postpro_texturefilter)
{
	SetWindowSize(screen_width, screen_height);
	if (target.id != 0)
		UnloadRenderTexture(target);
	target = InitRenderTarget(screen_width, screen_height, postpro_texturefilter);
}
