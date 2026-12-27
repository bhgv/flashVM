# fvm_pbj_validate_control_banks

[English](FVM_PBJ_VALIDATE_CONTROL_BANKS.md) · [ShaderData](AVM2_SWF10_SHADER_DATA.ru.md) · [Туториал](../examples/embedding/pbj_player10/README.ru.md)

Заголовок: [flashvm/pbj.h](../include/flashvm/pbj.h). Библиотека: flashvm; C90/C++98, с v0.2613.

Проверяет историческую совместимость банков IF и SELECT без компиляции и исполнения PBJ. [Исходник](../src/capi/pbj_control.c).

## Синтаксис и параметры

```c
FVM_Result fvm_pbj_validate_control_banks(const FVM_Pbj *program);
```

- **program:** живой заимствованный неизменяемый [каталог](FVM_PBJ_OPEN.ru.md); сохраняется без изменений.

## Результаты и время жизни

[`FVM_OK`](../include/flashvm/flashvm.h#L44): условие каждого IF целочисленное; условие каждого SELECT целочисленное, результат и оба выбираемых значения принадлежат одному банку. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47): пустой указатель, неверная запись управления или несовместимые банки. Без выделения памяти, обратных вызовов и ввода-вывода. С 0.2628 проход
заполнения сохраняет результат проверки банков в неизменяемом каталоге.
Чтение результата занимает постоянное время без дополнительного обхода.
Последующая корректная запись не скрывает первый отказ. Прерванное
заполнение не публикует сводку.

Это узкая историческая проверка, не доказательство инициализации, поддержанности команд, корректности потока данных или конечности результатов. Программа может пройти её, но не пройти создание или исполнение плана. Необработанный каталог доступен даже при отклонении комбинации банков. AS3 ShaderData выполняет проверку до публикации описаний; неверные комбинации вызывают ArgumentError #2004. См. [профиль плана](FVM_PBJ_NUMBER_PLAN_CREATE_PROFILE.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Pbj` | struct | [src/capi/pbj_private.h:25](../src/capi/pbj_private.h#L25) |
| `fvm_pbj_validate_control_banks` | function | [include/flashvm/pbj.h:161](../include/flashvm/pbj.h#L161) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
