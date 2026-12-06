#include "eng_scene.h"

#include "eng_json.h"
#include "eng_scene_json.h"

//---------------------------------------------------------
// Module specific Functions Definition
//---------------------------------------------------------

Scene LoadSceneFile(const char *fileName)
{
    cJSON* json = ReadJsonFile(fileName);
    if (json == NULL)
        return (Scene){0};
    Scene scene = ParseSceneJson(json);
    cJSON_Delete(json);
    return scene;
}
