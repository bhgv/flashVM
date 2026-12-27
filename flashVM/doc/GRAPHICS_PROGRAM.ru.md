# Нативные пары программ AGAL1 (R14/R15)

[English](GRAPHICS_PROGRAM.md) · [Устройство](GRAPHICS_DEVICE.ru.md) · [Учебный пример](../examples/embedding/graphics_program/README.ru.md)

Программа — ресурс потока владельца в общей ограниченной таблице
токенов вместе с буферами вершин/индексов и хранилищем текстур. C API
позволяет будущей привязке интерпретатора и JIT AVM2, хосту DisVM и
самостоятельному рендереру использовать один декодер и эталонный
вычислитель. В этой версии ActionScript Program3D ещё не предоставляется.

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

## API

| Функция | Назначение |
| --- | --- |
| [fvm_graphics_program_create](FVM_GRAPHICS_PROGRAM_CREATE.ru.md) | Пустой ресурс. |
| [fvm_graphics_program_upload](FVM_GRAPHICS_PROGRAM_UPLOAD.ru.md) | Атомарное декодирование и связывание. |
| [fvm_graphics_program_run](FVM_GRAPHICS_PROGRAM_RUN.ru.md) | Вычисление выбранной стадии. |
| [fvm_graphics_program_dispose](FVM_GRAPHICS_PROGRAM_DISPOSE.ru.md) | Освобождение токена. |
| [fvm_graphics_program_glsl](FVM_GRAPHICS_PROGRAM_GLSL.ru.md) | Выдать текст GLSL. |

Тесты генерируют записи из читаемых рецептов и проверяют все перечисленные
команды, строки матриц, маски/swizzle, алиасинг, связь, ошибочный вход,
откат замены, неопределённые вычисления, discard и потерю контекста.
Выборка текстур, косвенная адресация, полная историческая валидация,
AS3 Program3D, интерполяция и отрисовка ещё не реализованы.
Вычисление не зависит от оконной системы и графических SDK.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_program_create` | function | [include/flashvm/graphics_program.h:54](../include/flashvm/graphics_program.h#L54) |
| `fvm_graphics_program_dispose` | function | [include/flashvm/graphics_program.h:84](../include/flashvm/graphics_program.h#L84) |
| `fvm_graphics_program_glsl` | function | [include/flashvm/graphics_program.h:106](../include/flashvm/graphics_program.h#L106) |
| `fvm_graphics_program_run` | function | [include/flashvm/graphics_program.h:77](../include/flashvm/graphics_program.h#L77) |
| `fvm_graphics_program_upload` | function | [include/flashvm/graphics_program.h:66](../include/flashvm/graphics_program.h#L66) |
<!-- source-links:end -->
