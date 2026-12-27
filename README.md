# Цифровой двойник технологического процесса

Курсовой проект по дисциплине «Основы программирования и алгоритмизации»  
ВГТУ · БИЦТ-261 · Вариант 15  
Студент — Бакулин Игорь Юрьевич  
Руководитель — О. В. Минакова

| Этап | Содержание | Проверка |
|---|---|---|
| [КТ1](#kt1) | Постановка задачи, входные данные, ограничения, схемы | Контрольные значения каждой ветви |
| [КТ2](#kt2) | Расчёт Q и оперативный контроль | Переходы между состояниями |
| [КТ3](#kt3) | Интерфейс, файлы и запись журнала | Изменение порогов и обработка ошибок |
| [КТ4](#kt4) | Статистика по выбранному интервалу | Сопоставление расчётов с результатами программы |

**Запуск в Visual Studio Insiders.** Откройте [kp.slnx](kp.slnx), выберите Release и x64, соберите решение сочетанием Ctrl+Shift+B. Откройте [run.cmd](run.cmd) из каталога проекта. Пункт 1 запускает реактор, пункт 2 — трубопровод. В обоих случаях 1 после чтения файла подтверждает предложенный интервал.

<a id="kt1"></a>

## КТ1. Модель и структура программы

### 1. Назначение и исходные данные

Программа последовательно читает показания X из файла. Для каждого показания она вычисляет индикатор Q, определяет состояние объекта и записывает результат в журнал. Накопленные индикаторы используются после завершения чтения для статистического анализа.

В двух редакциях варианта 15 заданы разные объекты. Выбор режима определяет единицу измерения, функцию преобразования, правило контроля и набор статистических характеристик.

#### Реактор · индивидуальная карточка, с. 15

X — концентрация реагента B в процентах. Доля вещества не может быть меньше нуля или больше целого, поэтому $0 \le X \le 100$. Серия содержит 70 измерений. Штатный диапазон X — от 30 до 55 % включительно. Условие сигнала по индикатору — строго $Q>61.93$. Для $Q[6..36]$ нужны среднее и медиана.

$$
Q(X)=\begin{cases}
3(X-30)+10, & 0\le X<30,\\
2\sqrt{X-30.5}+45, & 30.5\le X\le55,\\
\dfrac{(X-55)^2}{6}+55, & 55<X\le100.
\end{cases}
$$

В карточке средняя ветвь начинается с 30, но $X-42.5+12=X-30.5$. На $30\le X<30.5$ вещественного корня нет. Программа сообщает об ошибке и останавливает серию, сохраняя исходные индексы. Отрицательный Q допустим, поскольку это расчётный индикатор, а X — процентная доля.

| X, % | Подстановка | Q |
|---:|---|---:|
|25|$3(25-30)+10$|−5|
|42.5|$2\sqrt{12}+45$|51.928203|
|52.5|$2\sqrt{22}+45$|54.380832 ≈ 54.38|
|61|$(61-55)^2/6+55$|61|

#### Трубопровод · сборник «Варианты заданий», с. 11

X — давление в МПа. Принято абсолютное давление, поэтому $X\ge0$. Контроль типа C ищет первое превышение накопленным абсолютным отклонением порога 120 при $Q_0=28$. На интервале нужны среднее, среднеквадратичное отклонение и количества значений строго выше и ниже среднего.

$$
Q(X)=\begin{cases}
10X, & 0\le X<2,\\
6X+8, & 2\le X<4,\\
3X+20, & X\ge4.
\end{cases}
$$

| X, МПа | Подстановка | Q |
|---:|---|---:|
|1.5|$10\cdot1.5$|15|
|2|$6\cdot2+8$|20|
|4|$3\cdot4+20$|32|

### Две блок-схемы преобразования данных

Поток **X → f(X) → Q → CONTROL → STATE**. Переход к очередной строке происходит после вывода результата.

![Схема потока измерений](docs/stream.jpg)

Анализ **Q[] → заданный интервал → STATISTICS**. Массив используется для расчёта статистики после завершения чтения.

![Схема расчёта статистики](docs/stats.jpg)

### Функции и файлы

[monitor.h](monitor.h) содержит типы, параметры по умолчанию и прототипы перед main. Вычислительные функции возвращают результаты без диалога с пользователем. Глобальных переменных нет.

| Модуль | Функции и назначение |
|---|---|
| [kursovoy.c](kursovoy.c) | main — меню и самопроверка. ask и configure — ввод. run — файлы. monitor — цикл. report, state_name и reason — вывод и объяснение состояния. |
| [sensor.c](sensor.c) | read_sensor принимает поток и адрес числа, различает значение, ошибочную строку, ошибку чтения и конец файла. |
| [model.c](model.c) | calculate_q проверяет X и возвращает Q через указатель. check_state возвращает State и обновляет сумму для трубы. |
| [statistics.c](statistics.c) | statistics проверяет границы и заполняет структуру результата. median сортирует копию выбранных значений. |

<a id="kt2"></a>

## КТ2. Расчёт индикатора и оперативный контроль

### 2. Алгоритм работы

1. Инициализировать настройки и обнулить накопитель S для новой серии.
2. Извлечь одно X. Проверить запись числа и область определения выбранной модели.
3. Вычислить Q, определить состояние, сохранить Q и вывести строку в журнал и на экран до следующего чтения.
4. После конца файла проверить размер серии и границы интервала. Вычислить характеристики и вывести итог.

### 3. Организация данных

| Данные | Тип | Назначение |
|---|---|---|
| model | Model | Выбор реактора или трубопровода |
| x, q | double | Одно измерение и его индикатор до округления |
| settings | Settings | Верхняя граница UCL, цель Q₀ и предел Smax |
| sum | double | Текущее накопленное отклонение |
| state | State | Норма, предупреждение или тревога |
| data | double[10000] | Индикаторы в порядке измерения |
| left, right | int | Индексы концов отрезка включительно |
| result | Statistics | Результат анализа отрезка |

### 4. Математическая модель и контрольные расчёты

Формулы и ручные подстановки для всех ветвей приведены в [КТ1](#kt1). При запуске проверяется контрольный пример из индивидуальной карточки.

$$
Q(52.5)=2\sqrt{52.5-30.5}+45=2\sqrt{22}+45\approx54.380832.
$$

Результат при округлении до сотых равен 54,38. При X = 30,5 % получается Q = 45. Если задать UCL = 45, равенство не вызывает тревоги.

У трубопровода в точке X = 2 МПа соседние ветви дают $10\cdot2=6\cdot2+8=20$. При X = 4 МПа получаем $6\cdot4+8=3\cdot4+20=32$. На первых трёх измерениях 1,5, 2 и 4 МПа вклады в сумму равны 13, 8 и 4. Итого S = 25.

### 5. Алгоритм оперативного контроля

![Схема выбора правила контроля](docs/control.jpg)

Серия проходит стадии **ИНИЦИАЛИЗАЦИЯ → РАБОТА → КОНЕЦ**. Во время работы каждое показание получает одно из трёх состояний. При ошибке данных серия переходит в **ОСТАНОВ** без расчёта итогов.

Для реактора проверка Q выполняется первой. В карточке задана только верхняя граница. Нижняя граница Q и окно FIFO для этих правил не требуются. Предупреждение по X дополнительно показывает выход из штатного режима.

| Модель | Условие | Состояние |
|---|---|---|
| Реактор | Q > UCL | ТРЕВОГА |
| Реактор | Q ≤ UCL и X вне [30, 55] | ПРЕДУПРЕЖДЕНИЕ |
| Реактор | Q ≤ UCL и X внутри [30, 55] | НОРМА |
| Трубопровод | S < Smax | НОРМА |
| Трубопровод | S = Smax | ПРЕДУПРЕЖДЕНИЕ |
| Трубопровод | S > Smax | ТРЕВОГА |

Для типа C применяется правило накопленного абсолютного отклонения из этого же сборника (варианты 3 и 30). До первого отсчёта сумма равна нулю.

$$
S_i=S_{i-1}+|Q_i-Q_0|,\quad Q_0=28,\quad S_{\max}=120.
$$

Равенство порогу ещё не является превышением. Первое превышение фиксируется однократно. Далее чтение продолжается до конца файла. Сумма не убывает, поэтому тревога сохраняется до новой серии.

<a id="kt3"></a>

## КТ3. Интерфейс и потоковая обработка

### 6. Запуск и результаты работы

Сценарий run.cmd выбирает кодировку UTF-8. Из Visual Studio с консолью UTF-8 приложение можно запустить сочетанием Ctrl+F5. Исходники используют стандартную библиотеку C99. Для MSVC включён режим C17.

Команды сборки и запуска из корня проекта для GCC или Clang

```sh
cc -std=c99 -Wall -Wextra -pedantic kursovoy.c model.c sensor.c statistics.c -lm -o kp
./kp
```

| Выбор | Действие | Файлы |
|---|---|---|
| 1 | Обработать ровно 70 концентраций | [reactor.txt](reactor.txt) → reactor_log.txt |
| 2 | Обработать от 1 до 10 000 показаний давления | [pipe.txt](pipe.txt) → pipe_log.txt |
| 3 | Ввести UCL, Q0 и Smax по очереди | Настройки действуют до выхода |
| 0 | Закончить работу | Журналы остаются на диске |

Файлы находятся в рабочем каталоге. В каждой строке одно число с точкой или запятой, без заголовка и единиц измерения. Используйте обычный текст без BOM. Примеры — учебные ряды. Перед повторным запуском сохраните нужный журнал отдельно, программа перезаписывает его. Для запуска без меню доступны аргументы `--reactor` и `--pipe`.

Пустая строка, нечисловой ввод, выход за область определения или неверная длина ряда прерывают расчёт. Частичные данные не используются для итогов. Для защиты от переполнения предел абсолютной величины настроек и давления равен $10^{140}$. Значения Q0 и Smax неотрицательны.

После чтения выберите **1** для предложенного интервала или **2** для ввода L и R. В интерфейсе индексы начинаются с нуля, номера измерений — с единицы. В частности, Q[6..36] — это измерения с 7-го по 37-е, всего 31. Такой выбор сохраняет индексацию исходного проекта. Для трактовки «с 6-го по 36-е измерение» задайте [5..35].

#### Настройки и результаты

Изменение порогов через пункт 3. Для возврата к исходным значениям введите 61.93, 28 и 120 или перезапустите программу.

![Настройка порогов в консоли](docs/settings.jpg)

Трубопровод при стандартных параметрах. На измерении 7 сумма равна 120. На измерении 8 прибавляется $|26-28|=2$, впервые получаем 122. Полная серия даёт 133.

![Накопление и превышение](docs/pipe.jpg)

Реактор при стандартных параметрах. Индикатор превысил UCL в пяти точках. Отдельно десять значений X вышли из штатного диапазона без превышения UCL.

![Конец серии реактора](docs/reactor.jpg)

Полные примеры вывода — [реактор](examples/reactor.txt) и [трубопровод](examples/pipe.txt).

<a id="kt4"></a>

## КТ4. Статистический анализ

Включаются обе границы, $0\le L\le R<N$. Длина отрезка $n=R-L+1$.

$$
\overline Q=\frac{1}{n}\sum_{i=L}^{R}Q_i,\qquad
\sigma=\sqrt{\frac{1}{n}\sum_{i=L}^{R}(Q_i-\overline Q)^2}.
$$

Среднее вычисляется последовательным уточнением $m_k=m_{k-1}+(Q-m_{k-1})/k$ с начальным значением, равным первому элементу. СКО относится ко всему выбранному ряду, делитель равен n. Равные среднему элементы пропускаются при обоих строгих сравнениях. Медиана находится сортировкой вставками на копии отрезка. При нечётной длине берётся центральный элемент, при чётной — полусумма двух центральных. Исходный порядок сохраняется.

Для проверки на бумаге можно выбрать трубопровод [0..2]. Ряд 15, 20, 32 даёт среднее $67/3$, два значения ниже среднего, одно выше. СКО равно $\sqrt{458}/3\approx 7.13364$.

| Ряд | Число значений | Среднее | Другие характеристики |
|---|---:|---:|---|
| Реактор, Q[6..36] | 31 | 49,66111871 | Медиана 53 |
| Трубопровод, Q[0..9] | 10 | 17,7 | СКО 13,15332658, выше среднего 5, ниже 5 |
| Трубопровод, Q[0..0] | 1 | 15 | СКО 0, выше среднего 0, ниже 0 |

**Ручная проверка отрезка Q[0..9].** Сумма индикаторов трубопровода равна 177. Сумма квадратов отклонений от 17,7 равна 1730,1. Отсюда $\sigma=\sqrt{1730.1/10}\approx13.15332658$. Индикаторы 20, 32, 26, 32 и 35 выше среднего, а 15, 0, 0, 17 и 0 ниже. При выборе отрезка из одной точки СКО равно нулю. Выбранный отрезок не меняет момент тревоги, зафиксированный во время чтения.

### 7. Тестирование программы

Сборка Release x64, MSVC v145. Тесты сопоставляют все 80 индикаторов с независимым расчётом, а среднее, медиану и СКО — с функциями стандартного модуля statistics в Python. Для запуска [тестового сценария](tests/check.py) из корня проекта после сборки выполните `python tests/check.py`. Можно передать путь к другой сборке первым параметром. Проверки используют временный каталог.

| № | Входная ситуация | Ожидаемый результат | Фактический результат | Итог |
|---:|---|---|---|---|
| 1 | Реактор, X = 52.5, UCL = 61.93 | 54.38, норма | 54.38083, норма | ✓ |
| 2 | X = 30.5, UCL = 45 | Q = 45, равенство | 45, норма | ✓ |
| 3 | X = 25, UCL = 61.93 | Q = −5, X ниже 30 | −5, предупреждение | ✓ |
| 4 | X = 62, UCL = 61.93 | Q ≈ 63.17, тревога | 63.16667, тревога | ✓ |
| 5 | X = 30 и 30.4999 | Нет корня | Останов с причиной | ✓ |
| 6 | Реактор, 69 или 71 точка | Ошибка длины | Итога нет | ✓ |
| 7 | Реактор, Q[6..36] | 49.66111871 и 53 | 49.66111871 и 53 | ✓ |
| 8 | Два X = 0 и 100 в начале серии | Медиана 156.25 | 156.25 | ✓ |
| 9 | Труба, X = 0 при S = 92 | S = 120, равенство | Предупреждение | ✓ |
| 10 | Затем X = 3 | Q = 26, S = 122 | Первая тревога, № 8 | ✓ |
| 11 | Труба, Q[0..9] | 17.7, СКО ≈ 13.15333, 5 и 5 | 17.7, 13.15332658, 5 и 5 | ✓ |
| 12 | Труба, X = 1.5, L = R = 0 | Среднее 15, СКО 0 | 15 и 0 | ✓ |
| 13 | 10 одинаковых X = 0.01 | СКО 0, счётчики 0 | 0, 0, 0 | ✓ |
| 14 | Труба, 10 000 / 10 001 строк | Расчёт / отказ | Расчёт / отказ | ✓ |
| 15 | Пустой файл, NaN, 2x, −1 МПа | Останов | Статистика не выведена | ✓ |
| 16 | Неверный R < L | Повторный запрос | Ввод исправлен, расчёт выполнен | ✓ |
| 17 | Конец файла pipe.txt после 10 измерений | Переход к статистике | Выведены характеристики Q[0..9] | ✓ |
| 18 | Повторный запуск трубопровода с исходными порогами | Накопление с нуля | Первое превышение снова на измерении 8 | ✓ |

### Исправления по КТ1

По замечаниям [№ 1](https://github.com/igor021020/kp/issues/1), [№ 2](https://github.com/igor021020/kp/issues/2) и [№ 3](https://github.com/igor021020/kp/issues/3) уточнены диапазон и область определения, оформлены формулы и ручные примеры, приложены схемы из каталога docs. Прототипы вынесены в заголовок, переменные объявлены в начале блоков. Чтение и контроль отделены от диалога. Убраны WinAPI, случайная генерация и динамическое выделение памяти. В начале выводятся назначение и контрольный пример. Нижняя граница Q из черновика не использована, поскольку индивидуальная карточка задаёт только UCL.

## Приложение. Исходный код на Си

Каждый блок содержит текст соответствующего файла решения.

<details>
<summary>monitor.h — Типы и прототипы</summary>

```c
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
```

</details>

<details>
<summary>kursovoy.c — Меню и обработка потока</summary>

```c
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
```

</details>

<details>
<summary>sensor.c — Чтение измерений</summary>

```c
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
```

</details>

<details>
<summary>model.c — Преобразование и контроль</summary>

```c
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
```

</details>

<details>
<summary>statistics.c — Статистический анализ</summary>

```c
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
```

</details>
