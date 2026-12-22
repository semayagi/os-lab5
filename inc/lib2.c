#include "lib.h"

#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdlib.h>

float E(int x)
{
    if (x <= 0)
    {
        errno = EDOM;
        return NAN;
    }

    double sum = 1.0; /* n = 0: 1 / 0! */
    double term = 1.0;
    for (long long n = 1; n <= (long long)x; ++n)
    {
        term /= (double)n; /* term is now 1 / n! */
        if (term == 0.0)   /* дальше члены ряда меньше точности double — сумма не изменится */
            break;
        sum += term;
    }

    return (float)sum;
}

// Реализация такая же, как в lib1
static char *translate_base(long x, unsigned int base)
{
    static const char digits[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    char reversed[sizeof(unsigned long) * CHAR_BIT];
    size_t digit_count = 0;
    int negative = x < 0;

    /* Избегаем переполнения при x = LONG_MIN */
    unsigned long value = negative
                              ? (unsigned long)(-(x + 1)) + 1UL
                              : (unsigned long)x;

    do
    {
        reversed[digit_count++] = digits[value % base];
        value /= base;
    } while (value != 0);

    size_t result_size = digit_count + (size_t)negative + 1;
    char *result = malloc(result_size);
    if (result == NULL)
    {
        errno = ENOMEM;
        return NULL;
    }

    size_t pos = 0;
    if (negative)
        result[pos++] = '-';

    while (digit_count > 0)
        result[pos++] = reversed[--digit_count];

    result[pos] = '\0';
    return result;
}

char *translation(long x)
{
    return translate_base(x, 3);
}
