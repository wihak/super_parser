#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <curl/curl.h>
#include "network.h"

struct MemoryBuffer {
    char *memory;
    size_t size;
};


static size_t write_callback(void *contents, size_t size, size_t number_of_characters, void *p_user) {
    size_t realsize = size * number_of_characters;
    struct MemoryBuffer *mem = (struct MemoryBuffer *)p_user;


    char *ptr = realloc(mem->memory, mem->size + realsize + 1);
    if (!ptr) {
        printf("[ERROR] Не хватило памяти!\n");
        return 0;
    }

    mem->memory = ptr;

    memcpy(&(mem->memory[mem->size]), contents, realsize);
    mem->size += realsize;
    mem->memory[mem->size] = 0;

    return realsize;
}

char* get_html(const char* url) {
    CURL *curl_handle;
    CURLcode res;

    struct MemoryBuffer chunk;
    chunk.memory = malloc(1);
    chunk.size = 0;

    curl_global_init(CURL_GLOBAL_ALL);
    curl_handle = curl_easy_init();

    if (curl_handle) {
        curl_easy_setopt(curl_handle, CURLOPT_URL, url);
        curl_easy_setopt(curl_handle, CURLOPT_WRITEFUNCTION, write_callback);
        curl_easy_setopt(curl_handle, CURLOPT_WRITEDATA, (void *)&chunk);
        curl_easy_setopt(curl_handle, CURLOPT_USERAGENT, "Mozilla/5.0 (Linux; x64)");

        res = curl_easy_perform(curl_handle);

        if (res != CURLE_OK) {
            printf("[ERROR] Ошибка скачивания: %s\n", curl_easy_strerror(res));
            free(chunk.memory); 
            chunk.memory = NULL;
        }

        curl_easy_cleanup(curl_handle);
    }

    curl_global_cleanup();

    return chunk.memory;
}