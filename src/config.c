#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "config.h"

int load_config(const char *filename, AppConfig *config) {
    FILE *file  = fopen(filename, "r");
    if (file == NULL) {
        printf("[ERROR] Не удалось открыть файл конфигурации: %s\n", filename);
        return 0;
    }

    char line[256]; 
    while (fgets(line, sizeof(line), file)) {
        line[strcspn(line, "\r\n")] = 0;

        char *delimiter = strchr(line, '=');
        if (delimiter == NULL) continue;

        *delimiter = '\0';
        char *key = line;
        char *value = delimiter + 1;

        if (strcmp(key, "threads") == 0) {
            config->threads = atoi(value); // atoi - (str -> int)
        } else if (strcmp(key, "max_depth") == 0) {
            config->max_depth = atoi(value);
        } else if (strcmp(key, "output_file") == 0) {
            strncpy(config->output_file, value, sizeof(config->output_file) - 1);
        } else if (strcmp(key, "target_tags") == 0) {
            strncpy(config->target_tags, value, sizeof(config->target_tags) - 1);
        } else if (strcmp(key, "url_list") == 0) {
            strncpy(config->url_list, value, sizeof(config->url_list) - 1);
        }
    }
    
    fclose(file);
    return 1;
}