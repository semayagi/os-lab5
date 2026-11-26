#pragma once

/*
 * E rejects x <= 0 by returning NAN and setting errno to EDOM.
 * translation returns a newly allocated, null-terminated string. The caller
 * owns the string and must release it with free(). On allocation failure,
 * translation returns NULL and leaves errno set by malloc(). Negative values
 * are represented with a leading '-'.
 */
float E(int x);
char *translation(long x);
