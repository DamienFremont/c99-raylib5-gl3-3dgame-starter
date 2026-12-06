#include "eng_scene.h"

#include <stdlib.h>
#include "eng_json.h"
#include "eng_scene_json.h"

//---------------------------------------------------------
// Module specific Functions Definition
//---------------------------------------------------------

Scene LoadSceneFile(const char *fileName)
{
    cJSON* json = ReadJsonFile(fileName);
    Scene scene = ParseSceneJson(json);
    cJSON_Delete(json);
    return scene;
}

void UnloadScene(Scene *scene)
{
    free(scene->nodes);
    scene->nodes = NULL;
    scene->nodesSize = 0;
}
