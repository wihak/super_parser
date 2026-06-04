#ifndef CONFIG_H
#define CONFIG_H

typedef struct {
    int threads;
    int max_depth;
    char output_file[256];
    char target_tags[32];
    char url_list[256];
} AppConfig;

int load_config(const char *filename, AppConfig *config);

#endif