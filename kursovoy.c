#include "monitor.h"

static const char *state_name(State state);

int main(void)
{
    puts("Цифровой двойник. Контроль концентрации реагента B и давления по индикатору Q.");
    puts(state_name(NORMAL));
    return 0;
}

static const char *state_name(State state)
{
    if (state == ALARM) return "ТРЕВОГА";
    if (state == WARNING) return "ПРЕДУПРЕЖДЕНИЕ";
    return "НОРМА";
}
