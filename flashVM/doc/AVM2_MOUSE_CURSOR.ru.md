# Стандартные курсоры Mouse (R10)

[English](AVM2_MOUSE_CURSOR.md) · [Урок AS3](../examples/actionscript/swf10_mouse_cursor/README.ru.md) · [Профили API](AVM2_API_PROFILE.ru.md)

Стандартный курсор — запрос непрозрачного контекста, а не дескриптор
окна или глобальная переменная системы. Интерпретатор и JIT используют
тот же C API, что и встраивающий хост. Видимость и форма независимы.

| Имя AS3 | Значение | C |
| --- | --- | --- |
| MouseCursor.AUTO | auto | [`FVM_CURSOR_AUTO`](../include/flashvm/mouse.h#L82) |
| MouseCursor.ARROW | arrow | [`FVM_CURSOR_ARROW`](../include/flashvm/mouse.h#L83) |
| MouseCursor.BUTTON | button | [`FVM_CURSOR_BUTTON`](../include/flashvm/mouse.h#L84) |
| MouseCursor.HAND | hand | [`FVM_CURSOR_HAND`](../include/flashvm/mouse.h#L85) |
| MouseCursor.IBEAM | ibeam | [`FVM_CURSOR_IBEAM`](../include/flashvm/mouse.h#L86) |

`Mouse.cursor` и класс MouseCursor доступны с профиля 10.0.
`Mouse.supportsCursor` с 10.1 возвращает декларацию хоста,
а `Mouse.supportsNativeCursor` с 10.2 читает независимую декларацию хоста
(начально false). С 10.2 Mouse.cursor принимает и [зарегистрированное
собственное имя](AVM2_CURSOR_IMAGE.ru.md).
Профиль берётся из вызывающего плана, не из главного фильма.
Неизвестная строка формы вызывает ArgumentError #2008, прежняя форма
сохранена. Hide/Show меняют лишь видимость.

## C API

[flashvm/mouse.h](../include/flashvm/mouse.h), новый независимый
[`FVM_CursorState`](../include/flashvm/mouse.h#L95); ABI 4 не меняется. Например:

```c
FVM_CursorState state;
FVM_Result status;
state.struct_size = sizeof(state);
status = fvm_input_set_cursor_persistent(context, 1);
if (status == FVM_OK)
{
    status = fvm_input_get_cursor_state(context, &state);
}
```

Вызовы — только в потоке владельца. Неверный размер структуры,
недопустимая форма или не 0/1 не меняют состояние и выход.
По умолчанию AUTO, видим, support=false. Хост объявляет
persistent только если умеет показывать постоянный указатель;
события указателя не зависят от этой декларации. Вызов
[`fvm_input_set_cursor_kind`](../include/flashvm/mouse.h#L125) не обращается к ОС. Хост считывает состояние
и выполняет отображение своей реализацией.

[fvm_input_resolve_cursor](FVM_INPUT_RESOLVE_CURSOR.ru.md) разрешает AUTO
по текущей сцене в явных координатах.

## Ограничения

[SDL-адаптер](AVM2_CURSOR_SDL.ru.md) применяет стандартные и анимированные цветные
формы, сохраняет курсор хоста. [MouseCursorData и регистрация](AVM2_CURSOR_DATA.ru.md)
используют общий реестр. Исторический приоритет выбора по тексту и кнопкам и проверка физических
устройств остаются следующими работами. Гарантии физического указателя нет. Новых файловых,
сетевых и браузерных разрешений нет.

[Исторический справочник Mouse (версионность)](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/ui/Mouse.html).

Известное свойство, недоступное профилю вызывающего, вызывает `ReferenceError` 1069 при чтении и 1056 при записи. Доступное свойство только для чтения при записи вызывает 1074. Тест из исходников проходит эти пути через оба движка.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_CURSOR_ARROW` | enum constant | [include/flashvm/mouse.h:83](../include/flashvm/mouse.h#L83) |
| `FVM_CURSOR_AUTO` | enum constant | [include/flashvm/mouse.h:82](../include/flashvm/mouse.h#L82) |
| `FVM_CURSOR_BUTTON` | enum constant | [include/flashvm/mouse.h:84](../include/flashvm/mouse.h#L84) |
| `FVM_CURSOR_HAND` | enum constant | [include/flashvm/mouse.h:85](../include/flashvm/mouse.h#L85) |
| `FVM_CURSOR_IBEAM` | enum constant | [include/flashvm/mouse.h:86](../include/flashvm/mouse.h#L86) |
| `FVM_CursorState` | struct | [include/flashvm/mouse.h:95](../include/flashvm/mouse.h#L95) |
| `fvm_input_get_cursor_state` | function | [include/flashvm/mouse.h:106](../include/flashvm/mouse.h#L106) |
| `fvm_input_resolve_cursor` | function | [include/flashvm/mouse.h:119](../include/flashvm/mouse.h#L119) |
| `fvm_input_set_cursor_kind` | function | [include/flashvm/mouse.h:125](../include/flashvm/mouse.h#L125) |
| `fvm_input_set_cursor_persistent` | function | [include/flashvm/mouse.h:132](../include/flashvm/mouse.h#L132) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
