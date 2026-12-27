#include "monitor.h"
#include <math.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

static int ask(const char *prompt, double low, double high, int integer, double *value);
static int configure(Settings *settings);
static const char *state_name(State state);
static const char *reason(Model model, State state, double x);
static void report(FILE *log, const char *format, ...);
static int monitor(Model model, Settings settings, FILE *input, FILE *log, int dialog);
static int run(Model model, Settings settings, int dialog);

int main(int argc, char *argv[])
{
    Settings settings = {DEFAULT_UCL, DEFAULT_TARGET, DEFAULT_LIMIT};
    double choice, sample;
    int success;

    puts("ЦИФРОВОЙ ДВОЙНИК  /  ВАРИАНТ 15  /  ИНИЦИАЛИЗАЦИЯ");
    puts("Контроль концентрации и давления по Q. Анализ измерений из файла.");
    if (!calculate_q(REACTOR, 52.5, &sample) || fabs(sample - 54.38) >= 0.005) {
        fputs("Ошибка контрольного расчёта.\n", stderr);
        return EXIT_FAILURE;
    }
    printf("Контрольный пример  X = 52.50 %%   Q = %.2f   [проверено]\n", sample);
    if (argc > 1) {
        if (argc == 2 && strcmp(argv[1], "--reactor") == 0)
            success = run(REACTOR, settings, 0);
        else if (argc == 2 && strcmp(argv[1], "--pipe") == 0)
            success = run(PIPELINE, settings, 0);
        else {
            fputs("Запуск: kp [--reactor | --pipe]\n", stderr);
            return EXIT_FAILURE;
        }
        return success ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    for (;;) {
        printf("\n1  Реактор        UCL = %.10g\n", settings.ucl);
        printf("2  Трубопровод    Q0 = %.10g   Smax = %.10g\n", settings.target, settings.limit);
        puts("3  Настроить пороги     0  Выход");
        if (!ask("Выбор > ", 0, 3, 1, &choice) || choice == 0) break;
        if (choice == 3) {
            if (!configure(&settings)) break;
        } else {
            run(choice == 1 ? REACTOR : PIPELINE, settings, 1);
        }
    }
    puts("КОНЕЦ");
    return EXIT_SUCCESS;
}

/* Запрос числа с проверкой диапазона. Конец ввода отменяет диалог. */
static int ask(const char *prompt, double low, double high, int integer, double *value)
{
    ReadStatus status;

    for (;;) {
        fputs(prompt, stdout);
        fflush(stdout);
        status = read_sensor(stdin, value);
        if (status == END || status == READ_ERROR) return 0;
        if (status == VALUE && *value >= low && *value <= high &&
            (!integer || floor(*value) == *value)) return 1;
        fprintf(stderr, "Введите %sчисло от %g до %g.\n", integer ? "целое " : "", low, high);
    }
}

/* Все три настройки меняются одновременно до начала новой серии. */
static int configure(Settings *settings)
{
    Settings next;

    puts("НАСТРОЙКА  /  стандартные значения 61.93, 28, 120");
    if (!ask("Реактор, верхняя граница UCL > ", -1e140, 1e140, 0, &next.ucl) ||
        !ask("Труба, целевое Q0 > ", 0, 1e140, 0, &next.target) ||
        !ask("Порог накопления Smax > ", 0, 1e140, 0, &next.limit)) return 0;
    *settings = next;
    return 1;
}

/* Русское название состояния для экрана и журнала. */
static const char *state_name(State state)
{
    if (state == ALARM) return "ТРЕВОГА";
    if (state == WARNING) return "ПРЕДУПРЕЖДЕНИЕ";
    return "НОРМА";
}

/* Пояснение к правилу, сработавшему при проверке текущей точки. */
static const char *reason(Model model, State state, double x)
{
    if (model == PIPELINE) {
        if (state == ALARM) return "S > Smax";
        if (state == WARNING) return "S = Smax";
        return "S < Smax";
    }
    if (state == ALARM) return "Q > UCL";
    if (state == WARNING) return x < 30.0 ? "X < 30%" : "X > 55%";
    return "X в режиме, Q <= UCL";
}

/* Один формат строки на экране и в текстовом файле. */
static void report(FILE *log, const char *format, ...)
{
    va_list args;

    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    va_start(args, format);
    vfprintf(log, format, args);
    va_end(args);
}

/* Обработка одного файла. Сумма и номер первой тревоги принадлежат одной серии. */
static int monitor(Model model, Settings settings, FILE *input, FILE *log, int dialog)
{
    double data[CAPACITY], x, q, sum = 0.0;
    int count = 0, first = -1, alarms = 0, warnings = 0;
    int maximum = model == REACTOR ? REACTOR_COUNT : CAPACITY;
    ReadStatus status;
    State state;
    double first_q = 0, first_sum = 0, choice, bound;
    int left = model == REACTOR ? FIRST_INDEX : 0;
    int right;
    Statistics result;

    if (model == REACTOR)
        report(log, "РАБОТА  /  Реактор, %%   UCL = %.10g\n", settings.ucl);
    else
        report(log, "РАБОТА  /  Трубопровод, МПа   Q0 = %.10g   Smax = %.10g\n",
               settings.target, settings.limit);
    while ((status = read_sensor(input, &x)) != END) {
        if (status != VALUE || count >= maximum || !calculate_q(model, x, &q)) {
            const char *error = "некорректная запись числа";
            if (status == READ_ERROR) error = "ошибка чтения";
            else if (count >= maximum) error = "слишком много измерений";
            else if (status == VALUE && model == REACTOR && x >= 30 && x < 30.5)
                error = "отрицательное подкоренное выражение";
            else if (status == VALUE) error = "X вне допустимого диапазона";
            fprintf(stderr, "Строка %d: %s.\n", count + 1, error);
            fprintf(log, "Строка %d: %s.\n", count + 1, error);
            return 0;
        }
        state = check_state(model, x, q, settings, &sum);
        data[count] = q;
        report(log, "[%02d] X=%7.5g  Q=%10.7g  ", count, x, q);
        if (model == PIPELINE) report(log, "S=%7.6g  ", sum);
        report(log, "%s  (%s)\n", state_name(state), reason(model, state, x));
        if (state == WARNING) ++warnings;
        if (state == ALARM) {
            if (first < 0) {
                first = count;
                first_q = q;
                first_sum = sum;
            }
            ++alarms;
        }
        ++count;
        if (fflush(log) != 0 || fflush(stdout) != 0) return 0;
    }
    report(log, "Конец файла. Измерений %d, предупреждений %d, тревог %d.\n",
           count, warnings, alarms);
    if (count == 0 || (model == REACTOR && count != REACTOR_COUNT)) {
        report(log, "Недостаточно данных. Требуется %s.\n",
               model == REACTOR ? "70 измерений" : "хотя бы одно измерение");
        return 0;
    }
    if (first >= 0) {
        report(log, "Первое превышение: измерение %d, Q[%d] = %.9g\n",
               first + 1, first, first_q);
        if (model == PIPELINE) report(log, "S при превышении = %.9g\n", first_sum);
    } else report(log, "Превышений нет.\n");
    right = model == REACTOR ? LAST_INDEX : count - 1;
    if (dialog) {
        printf("Интервал Q[%d..%d].  1  Принять    2  Задать свой\n", left, right);
        if (!ask("Выбор > ", 1, 2, 1, &choice)) return 0;
        if (choice == 2) {
            if (!ask("Левый индекс L > ", 0, count - 1, 1, &bound)) return 0;
            left = (int)bound;
            if (!ask("Правый индекс R > ", left, count - 1, 1, &bound)) return 0;
            right = (int)bound;
        }
    }
    if (!statistics(model, data, count, left, right, &result)) return 0;
    report(log, "СТАТИСТИКА  Q[%d..%d]   n = %d\n", left, right, right - left + 1);
    report(log, "Среднее = %.10g\n", result.mean);
    if (model == REACTOR) {
        report(log, "Медиана = %.10g\n", result.median);
    } else {
        report(log, "СКО = %.10g   Выше среднего = %d   Ниже среднего = %d\n",
               result.deviation, result.above, result.below);
    }
    return 1;
}

/* Открывает только файлы выбранной модели. Возвращает 1 после успешной записи. */
static int run(Model model, Settings settings, int dialog)
{
    const char *source = model == REACTOR ? "reactor.txt" : "pipe.txt";
    const char *destination = model == REACTOR ? "reactor_log.txt" : "pipe_log.txt";
    FILE *input, *log;
    int success;

    input = fopen(source, "r");
    if (!input) {
        perror(source);
        return 0;
    }
    log = fopen(destination, "w");
    if (!log) {
        perror(destination);
        fclose(input);
        return 0;
    }
    report(log, "ИНИЦИАЛИЗАЦИЯ  %s -> %s\n", source, destination);
    success = monitor(model, settings, input, log, dialog);
    if (fclose(input) != 0) success = 0;
    report(log, "%s\n", success ? "КОНЕЦ" : "ОСТАНОВ. Итог не рассчитан.");
    if (ferror(log)) success = 0;
    if (fclose(log) != 0) success = 0;
    if (!success) fprintf(stderr, "Серия не завершена. Проверьте %s и %s.\n", source, destination);
    return success;
}
