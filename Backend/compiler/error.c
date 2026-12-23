#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include "error.h"

void fatal(int line, const char *fmt, ...)
{
    va_list args;

    if (line > 0)
        fprintf(stderr, "Error (line %d): ", line);
    else
        fprintf(stderr, "Error: ");

    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);

    fprintf(stderr, "\n");
    exit(1);
}
