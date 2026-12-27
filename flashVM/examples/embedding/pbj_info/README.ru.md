# Чтение параметра PBJ и метаданных значения по умолчанию

[English](README.md) · [Руководство](../../../doc/PBJ_INFO.ru.md) · [Исходник](main.c)

Туториал формирует входное объявление gain и его float-метаданные
defaultValue в памяти. Это не исполняемый шейдер: цель — просмотр
типизированных описаний, с которыми работает адаптер ShaderData.
Не нужны SDK, внешний PBJ, GPU или AS-компилятор.

```sh
mkdir -p build-pbj
(cd build-pbj && cmake ../flashVM -DFVM_DEFS_FILE="$PWD/../flashVM/cmake/profiles/minimal-jit.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON)
cmake --build build-pbj --target flashvm_examples_embedding_pbj_info_main
./build-pbj/flashvm_examples_embedding_pbj_info_main
```

Ожидаемый stdout:

```text
PBJ gain:float default=2.0
PBJ last output: last (r3)
```

## Шаги

1. Записать скалярное входное объявление с маской R, затем META2 с
   ключом defaultValue и binary32 2.0. Комментарии объясняют поля и
   порядок байтов.
2. [fvm_pbj_open](../../../doc/FVM_PBJ_OPEN.ru.md) копирует и структурно
   проверяет байты.
3. [fvm_pbj_parameter_info](../../../doc/FVM_PBJ_PARAMETER_INFO.ru.md)
   читает объявление по индексу записи. Имя заимствует память программы.
4. [fvm_pbj_metadata_info](../../../doc/FVM_PBJ_METADATA_INFO.ru.md)
   читает owner_record, тип, число ячеек и точные биты. Проверить тип и
   количество, прежде чем читать активный член union.
5. [fvm_pbj_binary32_number](../../../doc/FVM_PBJ_BINARY32_NUMBER.ru.md)
   преобразует конечное значение; [fvm_pbj_type_name](../../../doc/FVM_PBJ_TYPE_NAME.ru.md)
   выдаёт постоянное имя. Вывести имя параметра с длиной.
6. До открытия дописать два разных объявления выхода в исходный буфер.
   [fvm_pbj_last_output](../../../doc/FVM_PBJ_LAST_OUTPUT.ru.md) возвращает
   регистр 3, так как его запись последняя, хотя предыдущая использует 9.
7. [fvm_pbj_close](../../../doc/FVM_PBJ_CLOSE.ru.md) освобождает каталог
   на всех путях после открытия. Заимствованные имена перестают действовать,
   числовые копии и постоянные имена типов остаются.

Пример не инициализирует автоматически регистры исполнителя. Эта политика
относится к отдельному адаптеру ShaderData/ShaderJob.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_binary32_number` | function | [include/flashvm/pbj_info.h:160](../../../include/flashvm/pbj_info.h#L160) |
| `fvm_pbj_close` | function | [include/flashvm/pbj.h:134](../../../include/flashvm/pbj.h#L134) |
| `fvm_pbj_last_output` | function | [include/flashvm/pbj_info.h:133](../../../include/flashvm/pbj_info.h#L133) |
| `fvm_pbj_metadata_info` | function | [include/flashvm/pbj_info.h:142](../../../include/flashvm/pbj_info.h#L142) |
| `fvm_pbj_open` | function | [include/flashvm/pbj.h:70](../../../include/flashvm/pbj.h#L70) |
| `fvm_pbj_parameter_info` | function | [include/flashvm/pbj_info.h:119](../../../include/flashvm/pbj_info.h#L119) |
| `fvm_pbj_type_name` | function | [include/flashvm/pbj_info.h:150](../../../include/flashvm/pbj_info.h#L150) |
<!-- source-links:end -->
