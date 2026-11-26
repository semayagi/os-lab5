#define _POSIX_C_SOURCE 200809L

#include "lib.h"

#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static char *skip_space(char *text)
{
    while (isspace((unsigned char)*text))
        ++text;
    return text;
}

static int parse_command(char *line, long *command, long *argument)
{
    char *end;
    char *start = skip_space(line);
    errno = 0;
    *command = strtol(start, &end, 10);
    if (end == start || errno == ERANGE)
        return 0;

    char *rest = skip_space(end);
    if (*command == 0)
        return *rest == '\0';
    if (*command != 1 && *command != 2)
        return 0;

    errno = 0;
    *argument = strtol(rest, &end, 10);
    if (rest == end || errno == ERANGE)
        return 0;
    return *skip_space(end) == '\0';
}

int main(void)
{
    char *line = NULL;
    size_t capacity = 0;
    puts("Программа 1: библиотека связана при сборке (libimplementation1).\n"
         "Команды: 1 x — E(x), где x > 0; 2 x — перевод x в двоичную систему; EOF — выход.");

    while (printf("> "), fflush(stdout), getline(&line, &capacity, stdin) != -1)
    {
        long command = -1;
        long argument = 0;
        if (!parse_command(line, &command, &argument))
        {
            puts("Некорректная команда. Ожидается: 1 x или 2 x.");
            continue;
        }

        if (command == 0)
        {
            puts("В программе 1 переключение реализаций не предусмотрено.");
        }
        else if (command == 1)
        {
            if (argument <= 0 || argument > INT_MAX)
            {
                puts("Для E(x) требуется целое x в диапазоне 1..INT_MAX.");
                continue;
            }
            errno = 0;
            float result = E((int)argument);
            if (isnan(result))
                fprintf(stderr, "E завершилась с ошибкой: %s\n", strerror(errno));
            else
                printf("E(%ld) = %.9g\n", argument, (double)result);
        }
        else
        {
            errno = 0;
            char *result = translation(argument);
            if (result == NULL)
                fprintf(stderr, "Не удалось преобразовать число: %s\n", strerror(errno));
            else
            {
                printf("Двоичная запись: %s\n", result);
                free(result);
            }
        }
    }

    free(line);
    return ferror(stdin) ? EXIT_FAILURE : EXIT_SUCCESS;
}
