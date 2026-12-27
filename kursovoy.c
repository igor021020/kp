#include "monitor.h"
#include <math.h>

static const char *state_name(State state);

int main(void)
{
    Settings settings = {DEFAULT_UCL, DEFAULT_TARGET, DEFAULT_LIMIT};
    double x[] = {25, 30.5, 42.5, 52.5, 61, 62, 1.5, 2, 4};
    double q, sum = 0;
    int index;
    State state;
    Model model;

    puts("Проверка расчёта Q и контроля концентрации и давления.");
    for (index = 0; index < 9; ++index) {
        model = index < 6 ? REACTOR : PIPELINE;
        if (!calculate_q(model, x[index], &q)) return 1;
        state = check_state(model, x[index], q, settings, &sum);
        printf("X = %.2f  Q = %.6f  %s\n", x[index], q, state_name(state));
        if (index == 3 && fabs(q - 54.38) >= 0.005) return 1;
    }
    return 0;
}

/* Русское название состояния для экрана и журнала. */
static const char *state_name(State state)
{
    if (state == ALARM) return "ТРЕВОГА";
    if (state == WARNING) return "ПРЕДУПРЕЖДЕНИЕ";
    return "НОРМА";
}
