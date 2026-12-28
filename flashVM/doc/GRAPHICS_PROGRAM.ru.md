# Нативные пары программ AGAL1 (R14/R15)

[English](GRAPHICS_PROGRAM.md) · [Устройство](GRAPHICS_DEVICE.ru.md) · [Учебный пример](../examples/embedding/graphics_program/README.ru.md)

Программа — ресурс потока владельца в общей ограниченной таблице
токенов вместе с буферами вершин/индексов и хранилищем текстур. C API
используется привязкой AS3 Program3D, обоими движками AVM2 и в будущем
хостом DisVM или самостоятельным рендерером.

## Архитектура и поддержанное подмножество

Семибайтовый заголовок AGAL1 определяет версию и стадию; каждая команда
занимает ровно 24 байта. Поля little endian декодируются в фиксированный
типизированный промежуточный план. Допускаются 1–200 команд на стадию.
Проверяются прямые источники, инициализация временных компонент, тип
назначения и полная запись выходного регистра. Каждый swizzle проверяется,
а чтение varying фрагментом должно быть покрыто записью вершиной.
Исходные массивы байтов не удерживаются. При отказе прежняя пара остаётся.

Прямые команды: mov, add, sub, mul, div, rcp, min, max, frc, sqt, rsq,
pow, log, exp, nrm, sin, cos, crs, dp3, dp4, abs, neg, sat, m33, m44,
m34, kil, sge, slt, sgn, seq, sne. Результаты xyz у nrm, crs, m33 и m34
не должны писать w. Источник матрицы — последовательные прямые константы;
читаются только выбранные строки. kil только во фрагменте. Вершина:
8 атрибутов, 128 констант, 8 временных, 8 выходов varying и op.
Фрагмент: 28 констант, 8 временных, 8 входов varying и oc.
Чтение выходных регистров запрещено.

CPU использует регистры binary32 и промежуточные double. Читаются только
выбранные компоненты; результат записывается после вычисления источников.
Неопределённые области, неконечные входы и переполнение отклоняются.
Это конечный эталон, а не утверждение о побитовом совпадении с GPU.
Отбрасывание фрагмента даёт явный флаг и нулевые выходы. Вход и выход —
записи вызывающего точного размера; при вычислении нет выделений.

Фиксированная пара планов учитывается в бюджете даже до загрузки.
При замене временно выделяется ещё одна ограниченная рабочая пара.
Логический бюджет не включает метаданные аллокатора и временную память.
Программа занимает слот ресурса и не вызывает операции буфера провайдера.
Потеря контекста и dispose освобождают программу; восстановление не оживляет
токен. Исходники шейдера и внутренние дескрипторы не выдаются через ABI.

## Выдача GLSL

Общий проверенный план выдаёт GLSL 1.20 и ESSL 1.00 без выделений.
Имена: `fvm_vaN` — атрибуты, `fvm_vcN`/`fvm_fcN` — прямые константы,
`fvm_vN` — varying; используются только нужные регистры. В ES varying
mediump с обеих сторон, fragment highp при наличии, иначе mediump.
Временный vec4 сохраняет алиасинг, записи учитывают маску; kill — discard.
Выходы gl_Position/gl_FragColor без конверсии координат Z и цвета.
Поведение драйвера для неопределённых областей и точность не гарантируются.
Программная Mesa проверила компиляцию всех принятых выражений на обоих
диалектах и пиксель треугольника, но это не интеграция провайдера.

## Привязка и константы контекста

Устройство хранит слабый выбранный токен программы, 128 вершинных
float4-констант и 28 фрагментных. Это фиксированная часть устройства,
не ресурс в динамическом бюджете байтов. Банки различны, нулевые при
создании. Обновление целиком проверяется до копирования; перезагрузка
программы и выбор другого токена не стирают банки. Удаление выбранной
программы снимает привязку, потеря контекста очищает также оба банка.
Вычисление использует тот же декодер и вычислитель, но с банком устройства
и атрибутами/varying вызывающего. [Выбор программы и загрузка констант AS3](AVM2_STAGE3D_PROGRAMS.ru.md) используют это состояние. Отдельное эталонное рисование использует это состояние; привязка GPU ещё не готова.

## API

| Функция | Назначение |
| --- | --- |
| [fvm_graphics_program_create](FVM_GRAPHICS_PROGRAM_CREATE.ru.md) | Пустой ресурс. |
| [fvm_graphics_program_upload](FVM_GRAPHICS_PROGRAM_UPLOAD.ru.md) | Атомарное декодирование и связывание. |
| [fvm_graphics_program_run](FVM_GRAPHICS_PROGRAM_RUN.ru.md) | Вычисление выбранной стадии. |
| [fvm_graphics_program_dispose](FVM_GRAPHICS_PROGRAM_DISPOSE.ru.md) | Освобождение токена. |
| [fvm_graphics_program_glsl](FVM_GRAPHICS_PROGRAM_GLSL.ru.md) | Выдать текст GLSL. |
| [fvm_graphics_program_bind](FVM_GRAPHICS_PROGRAM_BIND.ru.md) | Выбрать или отвязать живую программу. |
| [fvm_graphics_program_get_bound](FVM_GRAPHICS_PROGRAM_GET_BOUND.ru.md) | Прочитать выбранный токен. |
| [fvm_graphics_program_set_constants](FVM_GRAPHICS_PROGRAM_SET_CONSTANTS.ru.md) | Копировать последовательные регистры. |
| [fvm_graphics_program_run_bound](FVM_GRAPHICS_PROGRAM_RUN_BOUND.ru.md) | Вычислить выбранный план с банком устройства. |

Тесты генерируют записи из читаемых рецептов и проверяют все перечисленные
команды, строки матриц, маски/swizzle, алиасинг, связь, ошибочный вход,
откат замены, неопределённые вычисления, discard и потерю контекста.
Доступны привязка атрибутов AS3, глубина/stencil и эталонное рисование. [AGAL1 tex и слоты текстур](GRAPHICS_TEX_PROGRAM.ru.md) поддерживают базовую выборку 2D. Косвенная адресация, неявный LOD, cube-выборка, поздняя загрузка констант ByteArray и полная историческая валидация остаются открытыми.
Вычисление не зависит от оконной системы и графических SDK.
[Чтение геометрии и атрибуты](GRAPHICS_VERTEX.ru.md) · [fvm_graphics_program_run_bound_vertex](FVM_GRAPHICS_PROGRAM_RUN_BOUND_VERTEX.ru.md).

[Индексированное эталонное рисование](GRAPHICS_DRAW.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_program_bind` | function | [include/flashvm/graphics_program.h:100](../include/flashvm/graphics_program.h#L100) |
| `fvm_graphics_program_create` | function | [include/flashvm/graphics_program.h:56](../include/flashvm/graphics_program.h#L56) |
| `fvm_graphics_program_dispose` | function | [include/flashvm/graphics_program.h:90](../include/flashvm/graphics_program.h#L90) |
| `fvm_graphics_program_get_bound` | function | [include/flashvm/graphics_program.h:106](../include/flashvm/graphics_program.h#L106) |
| `fvm_graphics_program_glsl` | function | [include/flashvm/graphics_program.h:155](../include/flashvm/graphics_program.h#L155) |
| `fvm_graphics_program_run` | function | [include/flashvm/graphics_program.h:83](../include/flashvm/graphics_program.h#L83) |
| `fvm_graphics_program_run_bound` | function | [include/flashvm/graphics_program.h:130](../include/flashvm/graphics_program.h#L130) |
| `fvm_graphics_program_run_bound_vertex` | function | [include/flashvm/graphics_vertex.h:120](../include/flashvm/graphics_vertex.h#L120) |
| `fvm_graphics_program_set_constants` | function | [include/flashvm/graphics_program.h:119](../include/flashvm/graphics_program.h#L119) |
| `fvm_graphics_program_upload` | function | [include/flashvm/graphics_program.h:70](../include/flashvm/graphics_program.h#L70) |
<!-- source-links:end -->
