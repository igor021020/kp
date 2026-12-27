#ifndef MONITOR_H
#define MONITOR_H
#include <stdio.h>

#define REACTOR_COUNT 70
#define CAPACITY 10000
#define DEFAULT_UCL 61.93
#define DEFAULT_TARGET 28.0
#define DEFAULT_LIMIT 120.0
#define FIRST_INDEX 6
#define LAST_INDEX 36

typedef enum { REACTOR = 1, PIPELINE } Model;
typedef enum { NORMAL, WARNING, ALARM } State;
typedef enum { READ_ERROR = -2, INVALID = -1, END = 0, VALUE = 1 } ReadStatus;
typedef struct { double ucl, target, limit; } Settings;
typedef struct { double mean, median, deviation; int above, below; } Statistics;

/* Читает одну строку. При VALUE записывает число по адресу value. */
ReadStatus read_sensor(FILE *stream, double *value);
/* Проверяет область определения. При успехе сохраняет Q и возвращает 1. */
int calculate_q(Model model, double x, double *q);
/* Определяет состояние и обновляет сумму отклонений только для трубы. */
State check_state(Model model, double x, double q, Settings settings, double *sum);
/* Интервал [left, right] включительный, индексы с нуля. 0 при ошибке. */
int statistics(Model model, const double data[], int count,
               int left, int right, Statistics *result);
#endif
