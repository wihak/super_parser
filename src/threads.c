#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include "main.h"

#define MAX_TASKS 2000
#define MAX_VISITED 2000

pthread_mutex_t mutex;
AppConfig shared_config;

// Структура задачи для парсера
typedef struct {
    char url[512];
    int depth;
} Task;

Task task_queue[MAX_TASKS];
int queue_head = 0;
int queue_tail = 0;

// История посещений, чтобы парсер не ходил по кругу
char visited[MAX_VISITED][512];
int visited_count = 0;
int active_threads = 0;

// Проверка: были ли мы уже на этой странице?
int is_visited(const char *url) {
    for (int i = 0; i < visited_count; i++) {
        if (strcmp(visited[i], url) == 0) return 1;
    }
    return 0;
}

// Вспомогательная функция для извлечения базового домена
void get_base_domain(const char *url, char *base_domain) {
    const char *domain_end = strstr(url + 8, "/"); // Пропускаем http:// или https://
    if (domain_end != NULL) {
        strncpy(base_domain, url, domain_end - url);
        base_domain[domain_end - url] = '\0';
    } else {
        strcpy(base_domain, url);
    }
}

// функция поиска ссылок (поддерживает относительные пути)
void extract_and_add_links(const char *html, const char *source_url, int current_depth) {
    if (current_depth >= shared_config.max_depth) return; 

    char base_domain[256];
    get_base_domain(source_url, base_domain);

    const char *ptr = html;
    // Ищем ЛЮБЫЕ ссылки
    while ((ptr = strstr(ptr, "href=\"")) != NULL) {
        ptr += 6; 
        const char *end = strchr(ptr, '"');
        if (end != NULL) {
            int len = end - ptr;
            if (len > 0 && len < 512) {
                char raw_url[512];
                strncpy(raw_url, ptr, len);
                raw_url[len] = '\0';

                char final_url[1024];
                // Если ссылка начинается с http, оставляем как есть
                if (strncmp(raw_url, "http", 4) == 0) {
                    strcpy(final_url, raw_url);
                } else {
                    // Если ссылка относительная, склеиваем ее с базовым доменом
                    if (raw_url[0] == '/') {
                        snprintf(final_url, sizeof(final_url), "%s%s", base_domain, raw_url);
                    } else {
                        snprintf(final_url, sizeof(final_url), "%s/%s", base_domain, raw_url);
                    }
                }

                pthread_mutex_lock(&mutex);
                if (queue_tail < MAX_TASKS && !is_visited(final_url)) {
                    strcpy(task_queue[queue_tail].url, final_url);
                    task_queue[queue_tail].depth = current_depth + 1;
                    queue_tail++;
                }
                pthread_mutex_unlock(&mutex);
            }
        }
        ptr++;
    }
}

// Основной рабочий цикл потока
void *thread_work(void *arg) {
    int thread_id = *(int *)arg;

    while (1) {
        Task current_task;
        int has_task = 0;

        pthread_mutex_lock(&mutex);
        if (queue_head < queue_tail) {
            current_task = task_queue[queue_head];
            queue_head++;
            
            if (!is_visited(current_task.url)) {
                strcpy(visited[visited_count], current_task.url);
                visited_count++;
                active_threads++;
                has_task = 1;
            }
        }
        
        int should_exit = (queue_head >= queue_tail && active_threads == 0);
        pthread_mutex_unlock(&mutex);

        if (should_exit) break;

        if (!has_task) {
            usleep(50000); 
            continue;
        }

        printf("[Поток %d] Парсинг (Глубина %d): %s\n", thread_id, current_task.depth, current_task.url);
        char *html = get_html(current_task.url);

        if (html != NULL) {
            pthread_mutex_lock(&mutex);
            int found = parse_html(html, shared_config.output_file, shared_config.target_tags, current_task.url);
            pthread_mutex_unlock(&mutex);

            printf("[INFO] Поток %d закончил парсинг. Найдено %d элементов.\n", thread_id, found);

            // Ищем новые ссылки для продолжения работы
            extract_and_add_links(html, current_task.url, current_task.depth);
            
            pthread_mutex_lock(&mutex);
            active_threads--;
            pthread_mutex_unlock(&mutex);
            free(html);
        } else {
            pthread_mutex_lock(&mutex);
            active_threads--;
            pthread_mutex_unlock(&mutex);
        }
    }
    pthread_exit(NULL);
}

// Запуск пула потоков
void controle_threads(const AppConfig *config, char urls[][512], int url_count) {
    int num_threads = config->threads;
    pthread_t threads[num_threads];
    int thread_ids[num_threads];

    shared_config = *config;
    pthread_mutex_init(&mutex, NULL);

    for (int i = 0; i < url_count; i++) {
        strcpy(task_queue[queue_tail].url, urls[i]);
        task_queue[queue_tail].depth = 0;
        queue_tail++;
    }

    printf("[INFO] Запущен парсер. Стартовых ссылок: %d. Макс. глубина: %d\n", url_count, config->max_depth);

    for (int i = 0; i < num_threads; i++) {
        thread_ids[i] = i + 1;
        pthread_create(&threads[i], NULL, thread_work, (void *)&thread_ids[i]);
    }

    for (int i = 0; i < num_threads; i++) {
        pthread_join(threads[i], NULL);
    }

    pthread_mutex_destroy(&mutex);
    printf("[INFO] Парсинг завершен. Обработано уникальных страниц: %d\n", visited_count);
}