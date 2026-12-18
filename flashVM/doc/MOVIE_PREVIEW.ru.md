# Локальное проигрывание и отладка ролика

[English](MOVIE_PREVIEW.md) · [C API отладки](DEBUG_API.ru.md) · [Отладчик IDE](../../ide/DEBUGGER.ru.md)

[`fvm_paired_preview_install`](../include/flashvm/movie_preview.h#L18) добавляет
`openMoviePreview` и `openMovieDebug` в объект ActionScript, принадлежащий
хосту. Подключите `flashvm/movie_preview.h` и библиотеку `flashvm`. Вызовите
функцию в потоке владельца с его [`FVM_Context`](../src/core/runtime.hpp#L353) и объектом ввода с корнем.
Результат — [`FVM_OK`](../include/flashvm/flashvm.h#L44) или ошибка регистрации. Объект ввода принадлежит
вызывающей стороне, которая публикует его для ActionScript.

В SDL-плеере методы доступны на `HostInput` при любом значении
`FVM_ENABLE_STYXRPC`. Согласованный со сценой SWD можно получить у
[SWL](../../linker/swl_build_swd.ru.md).

`openMovieDebug(movieHex, fps, swdHex, startAtSource)` принимает полный SWF
в строчном hex и целую или дробную частоту от 1 до 60 кадров в секунду.
Необязательный SWD также передаётся в строчном hex. Для отладки действий
передайте пустую строку. Необязательное логическое значение задаёт поиск
строки исходника для первой остановки. При передаче символов значение
по умолчанию равно true.

Дескриптор владеет отдельной VM и копирует состояние по вызову `tick()`.
Тогда доступны `debugStop`, `debugUnit`, `debugLine` и `debugText`, а также
`output` и последний завершённый растр. Результат false означает завершение
исполнения. `point(unit, line, enabled)` ставит в очередь точку по номеру
единицы SWD и строке, считая с единицы. После `tick()` можно прочитать
счётчик подтверждений `debugPointAck` и статус `debugPointStatus`.

`control(command, stop)` ставит в очередь команду для наблюдаемого номера
остановки. Пауза с номером команды 1 запрашивается во время исполнения.
Продолжение — 2. Команды 3–5 задают Step, Next и Finish по действиям AVM1,
а команды 6–8 — по строкам исходника. При занятой очереди или устаревшем
номере остановки возвращается false. Вызов `close()` будит VM и дожидается
её потока даже на остановке. Сборка мусора дескриптора тоже закрывает VM.

`openMoviePreview(movieHex)` возвращает дескриптор обычного проигрывания с
`tick()` и `close()`. Обе фабрики требуют растеризатор. См. [нативные
методы гостя](../src/core/movie_debug/player_preview_debug.cpp) и
[проверку обычного SDL-плеера](../../ide/tests/check_local_movie_debugger.py).

Для ролика с `asinc` поле `debugTasks` начинается с ID выбранного
потока. Далее идут строки `ID состояние` для живых потоков. Поток 0
соответствует шкале времени. Буква `r` означает исполнение, `p` — запрос
паузы, `s` — остановку. Метод `selectTask(id)` выбирает живой поток
или шкалу. Перед отправкой команды вызовите `tick()` и прочитайте его
остановку. Номера остановок уникальны в пределах ролика. При смене потока
читаются его стек и локальные значения. Потоки используют общие SWD и
условные точки исходника. Каждый поток проверяет условия в своём кадре
и хранит собственный шаг по исходнику. Поток без карты выполняет шаг
по действиям AVM1. При закрытии ролика ожидающие потоки пробуждаются
до ожидания их выхода.

Парный рабочий стол AS3 запускает тот же отладчик через
`StyxTerminal.openMovieDebug(movieHex, fps, swdHex, startAtSource)`. Этот
вызов принимает все четыре аргумента. Команда
`controlMovieDebug(guest, command, stop)` использует те же числовые коды.
Терминал проверяет принадлежность дескриптора контексту и вызывает штатную
функцию гостя. Для гостя отладки `tickMoviePreview(guest)` возвращает копию
`[rate, revision, image, output, stop, line, debugText, alive, unit, pointAck, pointStatus]`.
Вызов `setMovieDebugPoint(guest, unit, line, enabled)` принимает номер модуля,
номер строки от единицы и число 1 для установки либо 0 для снятия. Логический
результат означает приём запроса в ящик гостя. Изменение `pointAck` подтверждает
обработку, нулевой `pointStatus` означает успех. Нулевой `stop` означает отсутствие удерживаемой остановки. Если `alive`
равно false, прочитайте последнее сообщение и вызовите
`closeMoviePreview(guest)`, чтобы дождаться потока гостя. Вызов `readMovieDebugPage(guest, query)`
копирует поля конкретного остановленного объекта. Для таймлайна передайте
`0 stop object cursor` с десятичными числами. Первый cursor равен нулю.
Ответ повторяет запрос, затем идут следующий cursor, признак полноты,
табуляция и записи Watch, разделённые точкой с запятой. Нулевой следующий
cursor завершает список. Просроченный или отклонённый запрос возвращает false.
SDL-сценарий раскрывает массив и проверяет поля за пределами первого снимка
в интерпретаторе и JIT.
[Парная SDL-проверка](../../ide/tests/check_as3_desktop_playback.py)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:353](../src/core/runtime.hpp#L353) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `fvm_paired_preview_install` | function | [include/flashvm/movie_preview.h:18](../include/flashvm/movie_preview.h#L18) |
<!-- source-links:end -->
