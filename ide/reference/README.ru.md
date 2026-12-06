# Справочник API IDE

[English](README.md) · [Редактор исходников](../CODE-EDITOR.ru.md)

В окне кода выберите **Built-ins** для стандартных функций текущего языка или **Extensions** для расширений FlashVM и DisVM. Пункт **Справка** в контекстном меню открывает статью. Локальные ссылки открываются в том же окне. **Назад** и **Вперёд** сохраняют место чтения, стрелки страниц переключают части длинных статей. **Копировать код** сохраняет отступы и переносы строк и заполняет буфер редактора.

Кнопка **Поиск** выводит подсказки по именам, объявлениям и тексту встроенных статей по мере ввода. Строка **История** повторяет один из прошлых запросов. Локальный запуск DesktopIDE хранит в SQLite 50 последних разных отправленных запросов. В Linux обычный путь — `$XDG_DATA_HOME/FlashVM/DesktopIDE/help-search.sqlite3`. Каталог SDL по умолчанию — `~/.local/share`. Если запускаете отдельный доверенный сеанс IDE, задайте `FVM_IDE_HISTORY=1` на стороне плеера FlashVM. Переменная `FVM_IDE_HISTORY_FILE` там же позволяет выбрать другой локальный файл.

| Раздел | Статья |
| --- | --- |
| Графика и таймлайн | [MovieClip](ru/MovieClip.md), [localToGlobal](ru/MovieClip.localToGlobal.md), [hitTest](ru/MovieClip.hitTest.md), [snapshotBitmap](ru/MovieClip.snapshotBitmap.md), [Button.setMask](ru/Button.setMask.md) |
| Растровые изображения и фильтры | [BitmapData](ru/flash.display.BitmapData.md), [copyPixels](ru/flash.display.BitmapData.copyPixels.md), [decodeImage](ru/flash.display.BitmapData.decodeImage.md), [flash.filters](ru/flash.filters.md), [applyFilter](ru/flash.display.BitmapData.applyFilter.md) |
| Массивы и строки | [Array](ru/Array.md), [sort](ru/Array.sort.md), [String](ru/String.md), [scalarOffset](ru/String.scalarOffset.md) |
| Текст | [TextField](ru/TextField.md), [setTextFormat](ru/TextField.setTextFormat.md), [onScroller](ru/TextField.onScroller.md), [TextFormat](ru/TextFormat.md), [getTextExtent](ru/TextFormat.getTextExtent.md) |
| Службы контейнера | [getURL](ru/getURL.md), [ExternalInterface.call](ru/flash.external.ExternalInterface.call.md), [trace](ru/trace.md) |
| Планирование и потоки | [Async](ru/Async.md), [AsyncTask](ru/AsyncTask.md), [thread](ru/thread.md), [Thread](ru/types/Thread.md) |
| Очереди и синхронизация | [channel](ru/channel.md), [Channel](ru/types/Channel.md), [mutex](ru/mutex.md), [Mutex](ru/types/Mutex.md) |
| Куча и метаданные | [gc](ru/gc.md), [metatable](ru/metatable.md) |
| Файлы FlashVM | [fs](ru/fs.md), [vfs](ru/vfs.md), [styxRpc](ru/styxRpc.md) |
| Парный терминал | [styxTerminal](ru/styxTerminal.md) |
| Файлы Limbo | [Sys](limbo/ru/Sys.md), [open](limbo/ru/Sys.open.md), [create](limbo/ru/Sys.create.md), [dirread](limbo/ru/Sys.dirread.md) |
| ActionScript 3 | [trace](as3/ru/trace.md) |

Каталог объединяет [сигнатуры и версии классического Flash](avm1.tsv), [API FlashVM](native.tsv), [поставляемые интерфейсы Limbo](../../disVM/module/) и объявления профиля редактирования AS3. Сборка статей включает существующие контракты и примеры FlashVM. Сигнатуры и версии сверены со справочником ActionScript 2. Сценарии применения опираются на учебник Flash 8.

Поиск охватывает все объявления каталога. Справка показывает доступные типы и значения по умолчанию, а ссылки на типы открывают их статьи. [Указатель реализации](guides.tsv) связывает методы и классы AVM1 с контрактами проекта. [Руководство Inferno](limbo-manuals.tsv) дополняет интерфейсы DisVM. Объявления AS3 ведут в справочник этого языка.

[Справочник ActionScript Flash](https://open-flash.github.io/mirrors/as2-language-reference/) · [Learning ActionScript 2.0 in Flash](https://open-flash.github.io/mirrors/learning-as2.pdf) · [Парная IDE](../DESKTOP-PAIRED.ru.md)
