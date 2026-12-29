# Нативные пары программ AGAL1 (R14/R15)

[English](GRAPHICS_PROGRAM.md) · [Устройство](GRAPHICS_DEVICE.ru.md) · [Учебный пример](../examples/embedding/graphics_program/README.ru.md)

Программа — ресурс потока владельца в общей ограниченной таблице
токенов вместе с буферами вершин/индексов и хранилищем текстур. C API
используется привязкой AS3 Program3D, обоими движками AVM2 и в будущем
хостом DisVM или самостоятельным рендерером.

R26: [Нативный допуск AGAL2](GRAPHICS_AGAL2.ru.md) — Явный флаг нативного API, 26 временных регистров, CPU и GLSL/ESSL; 162 проверки версии/номера, 52 отказа чтения неинициализированных компонент, Mesa пиксельный эталон. Остальные лимиты и Standard не изменены.

## Архитектура и поддержанное подмножество

Семибайтовый заголовок AGAL1 определяет версию и стадию; каждая команда
занимает ровно 24 байта. Поля little endian декодируются в типизированный промежуточный план точного размера. Допускаются 1–200 команд на стадию.
Проверяются прямые/поддержанные косвенные источники, инициализация временных компонент, тип
назначения и полная запись выходного регистра. Каждый swizzle проверяется,
а чтение varying фрагментом должно быть покрыто записью вершиной.
Исходные массивы байтов не удерживаются. При отказе прежняя пара остаётся.

Прямые команды: mov, add, sub, mul, div, rcp, min, max, frc, sqt, rsq,
pow, log, exp, nrm, sin, cos, crs, dp3, dp4, abs, neg, sat, m33, m44,
m34, kil, tex, sge, slt, sgn, seq, sne. Результаты xyz у nrm, crs, m33 и m34
не должны писать w. Источник матрицы — последовательные прямые либо косвенные константы;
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

С 0.2802 до загрузки учитывается заголовок, при успехе — два массива декодированных команд точной длины.
При замене проверяется итоговый бюджет и выделяется ещё одна ограниченная рабочая пара. См. [хранилище AGAL2](GRAPHICS_AGAL2.ru.md#tokens-02802).
Логический бюджет не включает метаданные аллокатора и временную память.
Хранилище программы занимает слот без операций буфера провайдера; tex при исполнении читает привязанные текстуры.
Потеря контекста и dispose освобождают программу; восстановление не оживляет
токен. Исходники шейдера и внутренние дескрипторы не выдаются через ABI.

## Косвенные вершинные константы (R15, v0.2725)

Подмножество AGAL1 допускает `vc[vaN.component+offset]` и
`vc[vtN.component+offset]`: знаковое 8-битное смещение, независимый swizzle
результата и добавление номера строки матрицы. Индексная компонента должна
быть инициализирована; атрибуты, используемые только для индекса, тоже
требуют привязки. [Исходный формат операнда AGAL](https://github.com/adobe/glsl2agal/blob/master/agalassembler/agal.h)
описывает банк, компоненту, смещение и косвенный флаг.
Резервные биты, другие индексные банки, косвенные источники кроме vc и
фрагментная косвенная адресация отклоняются. CPU округляет конечный
индекс к нулю перед добавлением смещения и строки матрицы; адрес
допустим только в 0–127. Ошибка чтения не публикует выходы.
Историческая семантика ошибочных/дробных индексов пока не подтверждена.

## Выдача GLSL

Общий проверенный план выдаёт GLSL 1.20 и ESSL 1.00 без выделений.
Имена: `fvm_vaN` — атрибуты, `fvm_vcN`/`fvm_fcN` — прямые константы,
`fvm_vN` — varying; в чисто прямых планах объявляются только нужные
регистры. Косвенный вершинный план использует `fvm_vc[128]` и для
прямых, и для косвенных констант; проверяемый доступ выдаёт нули при
ошибке индекса (CPU отклоняет вызов). Бэкенд должен проверить объём
вершинных uniform и поддержку динамического индекса. В ES varying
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
[AGAL tex и текстурные слоты](GRAPHICS_AGAL_TEXTURE.ru.md) реализованы для RGBA/DXT1/DXT5 с хранилищем RGBA8. Автоматический эталонный LOD и подмножество косвенных vc поддержаны. Полная историческая валидация, прочие банки и реальный GPU остаются открытыми.
[Чтение геометрии и атрибуты](GRAPHICS_VERTEX.ru.md) · [fvm_graphics_program_run_bound_vertex](FVM_GRAPHICS_PROGRAM_RUN_BOUND_VERTEX.ru.md).

[Индексированное эталонное рисование](GRAPHICS_DRAW.ru.md).

[Запрос состояния сэмплера](FVM_GRAPHICS_PROGRAM_SAMPLER.ru.md) · [Текстурная команда AGAL](GRAPHICS_AGAL_TEXTURE.ru.md).


0.2799: [Расширенный банк fc AGAL2](GRAPHICS_AGAL2.ru.md#fc-02799) — 64 константы фрагмента, отдельная явная запись C API, старый предел 28, CPU/растеризатор/GLSL; 130 комбинаций, матрицы, откат и потеря контекста. Standard пока не объявлен.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_program_bind` | function | [include/flashvm/graphics_program.h:160](../include/flashvm/graphics_program.h#L160) |
| `fvm_graphics_program_create` | function | [include/flashvm/graphics_program.h:58](../include/flashvm/graphics_program.h#L58) |
| `fvm_graphics_program_dispose` | function | [include/flashvm/graphics_program.h:150](../include/flashvm/graphics_program.h#L150) |
| `fvm_graphics_program_get_bound` | function | [include/flashvm/graphics_program.h:166](../include/flashvm/graphics_program.h#L166) |
| `fvm_graphics_program_glsl` | function | [include/flashvm/graphics_program.h:243](../include/flashvm/graphics_program.h#L243) |
| `fvm_graphics_program_run` | function | [include/flashvm/graphics_program.h:122](../include/flashvm/graphics_program.h#L122) |
| `fvm_graphics_program_run_bound` | function | [include/flashvm/graphics_program.h:201](../include/flashvm/graphics_program.h#L201) |
| `fvm_graphics_program_run_bound_vertex` | function | [include/flashvm/graphics_vertex.h:120](../include/flashvm/graphics_vertex.h#L120) |
| `fvm_graphics_program_set_constants` | function | [include/flashvm/graphics_program.h:179](../include/flashvm/graphics_program.h#L179) |
| `fvm_graphics_program_upload` | function | [include/flashvm/graphics_program.h:70](../include/flashvm/graphics_program.h#L70) |
<!-- source-links:end -->
