# Привязка полноэкранного окна к Stage

[English](FVM_STAGE_SET_FULLSCREEN_HOST.md) · [Stage и события](AVM2_SCENES_EVENTS.ru.md#полноэкранный-режим)

[`fvm_stage_set_fullscreen_host`](../include/flashvm/stage_fullscreen.h#L57) из [flashvm/stage_fullscreen.h](../include/flashvm/stage_fullscreen.h)
регистрирует необязательный адаптер окна в `libflashvm`. Вызовите функцию
у владельца ВМ после импорта корня AS3 через [`fvm_swf_root`](../include/flashvm/swf.h#L146) и перед первым тактом. Передайте
контекст `context`, функцию `host` и её аргумент `userdata`. Нулевая
функция снимает привязку. Хост владеет состоянием до последнего вызова
или уничтожения контекста. При замене или снятии активной привязки
сначала запрашивается выход у прежнего адаптера.

Адаптер работает синхронно у владельца окна без повторного входа в ВМ.
Он получает операцию, указатель на изменяемый [`FVM_StageFullscreenDisplay`](../include/flashvm/stage_fullscreen.h#L20)
и заимствованный `userdata`. [`FVM_STAGE_FULLSCREEN_QUERY`](../include/flashvm/stage_fullscreen.h#L13) опрашивает окно.
[`FVM_STAGE_FULLSCREEN_ENTER`](../include/flashvm/stage_fullscreen.h#L14) и [`FVM_STAGE_FULLSCREEN_LEAVE`](../include/flashvm/stage_fullscreen.h#L15) запрашивают
смену режима. При успехе запишите ширину и высоту монитора в логических
единицах экрана и подтверждённое поле `active` (ноль или единица). При
отсутствии экрана верните [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48), при отказе в переходе
[`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49). Указатель вывода действителен только во время вызова.

Установка возвращает [`FVM_OK`](../include/flashvm/flashvm.h#L44) при успехе, в том числе в контекстах AVM1.
Ошибочный контекст или вызов из сценария возвращает [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47).
Сбой выделения памяти возвращает [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46). При неудачном
выходе сохраняется прежний адаптер и возвращается ошибка выхода.
Хост может работать без адаптера. Настольный плеер SDL устанавливает
его для обычного окна фильма.

```c
result = fvm_stage_set_fullscreen_host(context, my_window_adapter, window);
if (result == FVM_OK)
{
    result = fvm_stage_sync_fullscreen(context, &placement);
}
```

Первый вызов устанавливает синхронный адаптер. Второй получает размеры
экрана до того, как их прочитает SWF. Используйте тот же поток владельца
при отрисовке. См. [контракт опроса](FVM_STAGE_SYNC_FULLSCREEN.ru.md)
и [адаптер SDL](../frontend/common/sdl_window_fullscreen.inc).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_STAGE_FULLSCREEN_ENTER` | macro / define | [include/flashvm/stage_fullscreen.h:14](../include/flashvm/stage_fullscreen.h#L14) |
| `FVM_STAGE_FULLSCREEN_LEAVE` | macro / define | [include/flashvm/stage_fullscreen.h:15](../include/flashvm/stage_fullscreen.h#L15) |
| `FVM_STAGE_FULLSCREEN_QUERY` | macro / define | [include/flashvm/stage_fullscreen.h:13](../include/flashvm/stage_fullscreen.h#L13) |
| `fvm_stage_set_fullscreen_host` | function | [include/flashvm/stage_fullscreen.h:57](../include/flashvm/stage_fullscreen.h#L57) |
| `fvm_stage_sync_fullscreen` | function | [include/flashvm/stage_fullscreen.h:64](../include/flashvm/stage_fullscreen.h#L64) |
| `FVM_StageFullscreenDisplay` | struct | [include/flashvm/stage_fullscreen.h:20](../include/flashvm/stage_fullscreen.h#L20) |
| `fvm_swf_root` | function | [include/flashvm/swf.h:146](../include/flashvm/swf.h#L146) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
