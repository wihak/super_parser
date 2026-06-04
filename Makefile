# Компилятор
CC = gcc
CFLAGS = -Wall -Wextra -g -I./include

LIBS = -lcurl -lpthread

# Названия
LIB_TARGET = lib_super_parser.a
TARGET = super_parser

# Исходные файлы
LIB_SRCS = src/network.c src/config.c src/parser.c src/threads.c
LIB_OBJS = $(LIB_SRCS:.c=.o)

# Цель
all: $(LIB_TARGET) $(TARGET)

# Перевод из .c -> .o
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Сборка статической библиотеки
$(LIB_TARGET): $(LIB_OBJS)
	ar rcs $(LIB_TARGET) $(LIB_OBJS)

# Сборка программы
$(TARGET): src/main.c $(LIB_TARGET)
	$(CC) $(CFLAGS) src/main.c -L. -l_super_parser -o $(TARGET) $(LIBS)
	rm -f src/*.o

# Очистка всех
clean:
	rm -f $(TARGET) $(LIB_TARGET) src/*.o