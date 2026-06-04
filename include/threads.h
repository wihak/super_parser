#ifndef THREADS_H
#define THREADS_H

#include "config.h"

// Функция, которая будет запускать многопоточный пул
void controle_threads(const AppConfig *config, char urls[][512], int url_count);
#endif