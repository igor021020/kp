#include "monitor.h"
#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdlib.h>

/* Прочитать всю строку даже при ошибке, чтобы не сдвинуть следующие отсчёты. */
ReadStatus read_sensor(FILE *stream, double *value)
{
    char line[128], *end;
    int symbol, bad = 0;
    size_t length = 0;
    double number;

    while ((symbol = fgetc(stream)) != EOF && symbol != '\n') {
        if (symbol == '\0' || length == sizeof line - 1) {
            bad = 1;
        } else {
            line[length++] = (char)(symbol == ',' ? '.' : symbol);
        }
    }
    if (ferror(stream)) return READ_ERROR;
    if (bad) return INVALID;
    if (symbol == EOF && length == 0) return END;

    line[length] = '\0';
    errno = 0;
    number = strtod(line, &end);
    if (end == line || errno == ERANGE || !isfinite(number)) return INVALID;
    while (isspace((unsigned char)*end)) ++end;
    if (*end != '\0') return INVALID;
    *value = number;
    return VALUE;
}
