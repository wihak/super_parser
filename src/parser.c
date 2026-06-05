#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.h"

int parse_html(const char *html, const char *output_filename, const char *target_tags, const char *source_url) {

    FILE *out = fopen(output_filename, "a");
    if (out == NULL) {
        printf("[ERROR] Не удалось открыть файл результатов: %s\n", output_filename);
        return 0;
    }

    const char *ptr;
    int count = 0;

    // href
    if (strstr(target_tags, "href") != NULL) {
        ptr = html; 
        while ((ptr = strstr(ptr, "href=\"")) != NULL) {
            ptr = ptr + 6; // Пропускаем символы 'href="'
            
            const char *end = strchr(ptr, '"'); // Ищем закрывающую кавычку
            if (end != NULL) {
                int length = end - ptr; 
                if (length > 0 && length < 512) {
                    fprintf(out, "%s;href;%.*s\n", source_url, length, ptr);
                    count++;
                }
            }
        }
    } 

    // img
    if (strstr(target_tags, "img") != NULL) {
        ptr = html;
        while ((ptr = strstr(ptr, "<img")) != NULL) {
            const char *src_ptr = strstr(ptr, "src=\"");
            if (src_ptr != NULL) {
                src_ptr = src_ptr + 5; 
                const char *end = strchr(src_ptr, '"');
                if (end != NULL) {
                    int length = end - src_ptr;
                    if (length > 0 && length < 512) {
                        fprintf(out, "%s;img;%.*s\n", source_url, length, src_ptr);
                        count++;
                    }
                }
            }
            ptr = ptr + 4; // Двигаемся дальше, чтобы не зациклиться
        }
    }
    
    // Создаем массив строк с названиями оставшихся <тегов>
    char *simple_tags[] = {"h1", "h2", "p", "div", "title", "span", "li"};
    int num_tags = 7;

    for (int i = 0; i < num_tags; i++) {
        if (strstr(target_tags, simple_tags[i]) != NULL) {
            ptr = html;
            
            // Ищем тег с открывающей скобкой
            char start_tag[16];
            sprintf(start_tag, "<%s", simple_tags[i]);
            int shift = strlen(start_tag);

            while ((ptr = strstr(ptr, start_tag)) != NULL) {
                ptr += shift; // Пропускаем название тега
                
                // Проверяем, что это именно нужный тег, а не похожий
                if (*ptr == ' ' || *ptr == '>' || *ptr == '\n') {
                    
                    // Пропускаем все атрибуты
                    const char *content_start = strchr(ptr, '>');
                    if (content_start != NULL) {
                        content_start += 1; 
                        
                        // Ищем конец текста
                        const char *content_end = strchr(content_start, '<');
                        if (content_end != NULL) {
                            int length = content_end - content_start;
                            
                            // Убираем пустые результаты
                            if (length > 0 && length < 2048) {
                                fprintf(out, "%s;%s;%.*s\n", source_url, simple_tags[i], length, content_start);
                                count++;
                            }
                        }
                    }
                }
                ptr++;
            }
        }
    }

    fclose(out);
    return count;

    fclose(out);
    return count;
}