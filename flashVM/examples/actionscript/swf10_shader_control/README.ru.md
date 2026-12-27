# Исторические IF, SELECT и частичный выход PBJ

[English](README.md) · [Каталог](../../README.md) · [Туториал C](../../embedding/pbj_player10/README.ru.md)

[Исходный ролик](ShaderControlMovie.as) самостоятельно формирует все данные PBJ в ByteArray. Проверяются инициализация выбранного выхода и два различных исторических целочисленных условия. Генерируемые ABC, SWF и PBJ не отслеживаются Git.

## Запуск

Соберите timeline runner с нативным тестовым профилем проекта; укажите действительный путь к runner и закреплённый внешний checkout Ruffle для исходников и импортов ASC.

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
  --runner build/workspace/vm/flashvm_tests_avm2_timeline \
  --ruffle /path/to/ruffle --swf-version 10 \
  flashVM/examples/actionscript/swf10_shader_control/ShaderControlMovie.as
```

Компилятор с оптимизацией ASC и без неё, интерпретатор и настоящий нативный JIT сравниваются с [ожидаемой трассой](ShaderControlMovie.trace.txt).

## Разбор программы

- IF проверяет любой ненулевой int; SELECT — ровно единицу. Широкое условие использует первый канал swizzle.
- В повторных числовых и растровых отсчётах незаписанные выбранные каналы остаются нулевыми.
- Вещественные условия IF/SELECT и смешанные банки выбора/результата SELECT вызывают ArgumentError #2004 при создании ShaderData; при ошибке замены byteCode прежнее описание сохраняется.
- Чтение незаписанного временного регистра по-прежнему отвергается при проверке плана, прежний растр не меняется.

| API | Роль |
| --- | --- |
| [ShaderData](../../../doc/AVM2_SWF10_SHADER_DATA.ru.md) | Копирует и анализирует PBJ; отклоняет несовместимые банки до публикации. |
| [ShaderJob](../../../doc/AVM2_SWF10_SHADER_JOB.ru.md) | Использует общий числовой профиль C в обоих движках. |
| [fvm_pbj_validate_control_banks](../../../doc/FVM_PBJ_VALIDATE_CONTROL_BANKS.ru.md) | Узкая ранняя проверка банков. |
| [fvm_pbj_number_plan_create_profile](../../../doc/FVM_PBJ_NUMBER_PLAN_CREATE_PROFILE.ru.md) | Явная инициализация выбранного выхода. |

[Закреплённые исторические условия](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/pixelbender_conditional) и [комбинации банков](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/pixelbender_select_kinds) используются независимо от исходного ролика. Полная историческая точность GPU и неконечных чисел не заявляется.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_number_plan_create_profile` | function | [include/flashvm/pbj_number_plan.h:143](../../../include/flashvm/pbj_number_plan.h#L143) |
| `fvm_pbj_validate_control_banks` | function | [include/flashvm/pbj.h:161](../../../include/flashvm/pbj.h#L161) |
<!-- source-links:end -->
