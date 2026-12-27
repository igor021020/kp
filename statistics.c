#include "monitor.h"
#include <math.h>

/* Сортировка вставками небольшой копии ряда реактора (до 70 значений). */
static double median(const double source[], int length)
{
    double sorted[REACTOR_COUNT];
    int index, position, middle = length / 2;

    for (index = 0; index < length; ++index) {
        position = index;
        while (position > 0 && sorted[position - 1] > source[index]) {
            sorted[position] = sorted[position - 1];
            --position;
        }
        sorted[position] = source[index];
    }
    if (length % 2 != 0) return sorted[middle];
    return (sorted[middle - 1] + sorted[middle]) / 2.0;
}

/* Два прохода по выбранному участку. СКО вычисляется с делителем n. */
int statistics(Model model, const double data[], int count,
               int left, int right, Statistics *result)
{
    int index, length;
    double difference, squares = 0.0;
    Statistics stats = {0};

    if (left < 0 || left > right || right >= count || count > CAPACITY) return 0;
    if (model == REACTOR && count > REACTOR_COUNT) return 0;
    length = right - left + 1;
    /* Для одинаковых отсчётов приращение точно равно нулю. */
    stats.mean = data[left];
    for (index = left + 1; index <= right; ++index)
        stats.mean += (data[index] - stats.mean) / (index - left + 1);
    if (model == REACTOR) {
        stats.median = median(data + left, length);
    } else {
        for (index = left; index <= right; ++index) {
            difference = data[index] - stats.mean;
            squares += difference * difference;
            if (difference > 0.0) ++stats.above;
            if (difference < 0.0) ++stats.below;
        }
        stats.deviation = sqrt(squares / length);
    }
    *result = stats;
    return 1;
}
