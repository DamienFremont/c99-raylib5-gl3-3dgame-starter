#include "eng_json.h"
#include <stdio.h>
#include <stdlib.h>
#include "eng_assets.h"

//---------------------------------------------------------
// Module specific Functions Definition
//---------------------------------------------------------

// Returns the parsed JSON (release with cJSON_Delete), or NULL on error.
cJSON* ReadJsonFile(const char *fileName) {
    char path[PATH_MAX];
    GetAssetPath(path, fileName);
    // open the file
    FILE *fp = fopen(path, "r");
    if (fp == NULL) {
        printf("Error: Unable to open the file: %s\n", path);
        return NULL;
    }
    // read the file contents into a null-terminated string
    char *buffer = (char *)malloc(JSON_FILE_BUFFER_SIZE);
    if (buffer == NULL) {
        printf("Error: Unable to allocate buffer for: %s\n", path);
        fclose(fp);
        return NULL;
    }
    size_t len = fread(buffer, 1, JSON_FILE_BUFFER_SIZE - 1, fp);
    // check buffer size (leave room for the terminator)
    if (len == JSON_FILE_BUFFER_SIZE - 1 && fgetc(fp) != EOF) {
        printf("Error: File too large (max %d bytes): %s\n", JSON_FILE_BUFFER_SIZE - 1, path);
        free(buffer);
        fclose(fp);
        return NULL;
    }
    fclose(fp);
    buffer[len] = '\0';
    // parse the JSON data
    cJSON* json = cJSON_Parse(buffer);
    if (json == NULL) {
        const char *error_ptr = cJSON_GetErrorPtr(); // points into buffer
        printf("Error: Invalid JSON in %s near: %.40s\n", path, error_ptr != NULL ? error_ptr : "?");
    }
    free(buffer);
    return json;
}
