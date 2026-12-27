#include "monitor.h"
int calculate_q(Model model, double x, double *q)
{
    (void)model; (void)x; (void)q;
    return 0;
}
State check_state(Model model, double x, double q, Settings settings, double *sum)
{
    (void)model; (void)x; (void)q; (void)settings; (void)sum;
    return NORMAL;
}
