#include "monitor.h"
#include <math.h>

/* Вычислить индикатор без подстановки нуля при ошибке области определения. */
int calculate_q(Model model, double x, double *q)
{
    double delta;

    if (!isfinite(x) || x < 0.0) return 0;
    if (model == REACTOR) {
        if (x > 100.0 || (x >= 30.0 && x < 30.5)) return 0;
        if (x < 30.0) {
            *q = 3.0 * (x - 30.0) + 10.0;
        } else if (x <= 55.0) {
            *q = 2.0 * sqrt(x - 30.5) + 45.0;
        } else {
            delta = x - 55.0;
            *q = delta * delta / 6.0 + 55.0;
        }
    } else {
        /* Запас для сумм и квадратов отклонений при расчёте СКО. */
        if (x > 1e140) return 0;
        if (x < 2.0) *q = 10.0 * x;
        else if (x < 4.0) *q = 6.0 * x + 8.0;
        else *q = 3.0 * x + 20.0;
    }
    return 1;
}

/* Сигнал по Q имеет приоритет над предупреждением по концентрации. */
State check_state(Model model, double x, double q, Settings settings, double *sum)
{
    if (model == REACTOR) {
        if (q > settings.ucl) return ALARM;
        if (x < 30.0 || x > 55.0) return WARNING;
    } else {
        *sum += fabs(q - settings.target);
        if (*sum > settings.limit) return ALARM;
        if (*sum == settings.limit) return WARNING;
    }
    return NORMAL;
}
