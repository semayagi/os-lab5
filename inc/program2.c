#define _POSIX_C_SOURCE 200809L

#include <dlfcn.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* Контракты библиотек. program2 не подключает lib.h и не линкуется с библиотеками:
 * знает только сигнатуры функций и имена символов, которые ищет через dlsym(). */
typedef float (*e_function)(int);
typedef char *(*translation_function)(long);

typedef struct
{
    void *handle;
    e_function calculate_e;
    translation_function translate;
    const char *path;
} Implementation;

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

static int load_implementation(const char *path, Implementation *implementation)
{
    void *handle = dlopen(path, RTLD_NOW | RTLD_LOCAL);
    if (handle == NULL)
    {
        fprintf(stderr, "dlopen(%s): %s\n", path, dlerror());
        return 0;
    }

    dlerror();
    e_function calculate_e = (e_function)dlsym(handle, "E");
    const char *error = dlerror();
    if (error != NULL)
    {
        fprintf(stderr, "dlsym(E) in %s: %s\n", path, error);
        dlclose(handle);
        return 0;
    }

    dlerror();
    translation_function translate = (translation_function)dlsym(handle, "translation");
    error = dlerror();
    if (error != NULL)
    {
        fprintf(stderr, "dlsym(translation) in %s: %s\n", path, error);
        dlclose(handle);
        return 0;
    }

    implementation->handle = handle;
    implementation->calculate_e = calculate_e;
    implementation->translate = translate;
    implementation->path = path;
    return 1;
}

static int close_implementation(Implementation *implementation)
{
    int result = 0;
    if (implementation->handle != NULL && dlclose(implementation->handle) != 0)
    {
        fprintf(stderr, "dlclose(%s): %s\n", implementation->path, dlerror());
        result = -1;
    }
    implementation->handle = NULL;
    return result;
}

int main(void)
{
    const char *paths[] = {"./libimplementation1.so", "./libimplementation2.so"};
    int active_index = 0;
    Implementation active = {0};
    if (!load_implementation(paths[active_index], &active))
        return EXIT_FAILURE;

    char *line = NULL;
    size_t capacity = 0;
    printf("Программа 2: реализация загружается во время работы (%s).\n"
           "Команды: 0 — переключить библиотеку; 1 x — E(x), x > 0; "
           "2 x — перевод числа; EOF — выход.\n", active.path);

    while (printf("> "), fflush(stdout), getline(&line, &capacity, stdin) != -1)
    {
        long command = -1;
        long argument = 0;
        if (!parse_command(line, &command, &argument))
        {
            puts("Некорректная команда. Ожидается: 0, 1 x или 2 x.");
            continue;
        }

        if (command == 0)
        {
            int next_index = 1 - active_index;
            Implementation next = {0};
            if (load_implementation(paths[next_index], &next))
            {
                close_implementation(&active); /* ошибку уже напечатали; новая библиотека загружена, продолжаем */
                active = next;
                active_index = next_index;
                printf("Подключена реализация: %s\n", active.path);
            }
        }
        else if (command == 1)
        {
            if (argument <= 0 || argument > INT_MAX)
            {
                puts("Для E(x) требуется целое x в диапазоне 1..INT_MAX.");
                continue;
            }
            errno = 0;
            float result = active.calculate_e((int)argument);
            if (isnan(result))
                fprintf(stderr, "E завершилась с ошибкой: %s\n", strerror(errno));
            else
                printf("E(%ld) = %.9g\n", argument, (double)result);
        }
        else
        {
            errno = 0;
            char *result = active.translate(argument);
            if (result == NULL)
                fprintf(stderr, "Не удалось преобразовать число: %s\n", strerror(errno));
            else
            {
                printf("Результат: %s\n", result);
                free(result);
            }
        }
    }

    int status = ferror(stdin) ? EXIT_FAILURE : EXIT_SUCCESS;
    free(line);
    if (close_implementation(&active) == -1)
        status = EXIT_FAILURE;
    return status;
}
