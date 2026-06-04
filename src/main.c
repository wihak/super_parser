#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "config.h"
#include "threads.h"

int main() {
    AppConfig config;
    char urls[100][512];
    int url_count = 0;
    int choice;

    // для консольного ввода
    printf("========================================\n");
    printf("     Универсальный парсер на Си      \n");
    printf("========================================\n");
    printf("1. Быстрый запуск (чтение из settings.ini)\n");
    printf("2. Интерактивная настройка (ручной ввод для парсинга одного сайта)\n");
    printf("========================================\n");
    printf("Ваш выбор (1 или 2): ");
    
    if (scanf("%d", &choice) != 1) choice = 1;
    getchar(); // Очищаем скрытый символ \n после ввода числа

    if (choice == 1) {
        printf("\n[INFO] Чтение настроек из файлов...\n");
        if (!load_config("settings.ini", &config)) {
            return 1; // Ошибка чтения конфига
        }
        
        FILE *url_file = fopen(config.url_list, "r");
        if (url_file == NULL) {
            printf("[ERROR] Не удалось открыть файл с адресами: %s\n", config.url_list);
            return 1;
        }
        char line[512];
        while (fgets(line, sizeof(line), url_file) && url_count < 100) {
            line[strcspn(line, "\r\n")] = 0;
            if (strlen(line) > 0) {
                strcpy(urls[url_count], line);
                url_count++;
            }
        }
        fclose(url_file);


    } else if (choice == 2) {
        printf("\n--- Интерактивная настройка ---\n");

        printf("\nВведите количество потоков (например, 4): ");
        scanf("%d", &config.threads);
        getchar(); 

        printf("Введите максимальную глубину поиска (0 - только текущая страница, 1 - на уровень вглубь, 2 - еще глубже и т.д.): ");
        scanf("%d", &config.max_depth);
        getchar();

        printf("\nКакие теги ищем? (через запятую, например h1,img): ");
        fgets(config.target_tags, sizeof(config.target_tags), stdin);
        config.target_tags[strcspn(config.target_tags, "\r\n")] = 0; 

        strcpy(config.output_file, "result.csv"); // Файл результата по умолчанию

        printf("\nВведите стартовую ссылку (например, http://books.toscrape.com/): ");
        char start_url[512];
        fgets(start_url, sizeof(start_url), stdin);
        start_url[strcspn(start_url, "\r\n")] = 0;

        strcpy(urls[0], start_url);
        url_count = 1;
        printf("\n[INFO] Настройка завершена. Запуск парсера...\n");

    } else {
        printf("[ERROR] Неверный выбор. Выход из программы.\n");
        return 1;
    }



    FILE *init_file = fopen(config.output_file, "w");
    if (init_file != NULL) {
        fprintf(init_file, "URL;Тег;Содержание\n");
        fclose(init_file);
    }

    controle_threads(&config, urls, url_count);

    return 0;
}