# Общие библиотеки SWF

[English](SWF_IMPORT_ASSETS.md) · [Совместимость SWF 1–8](SWF8_ROADMAP.ru.md)

`ImportAssets` в SWF 5–7 и `ImportAssets2` в SWF 8 связывают экспортированные
символы другого фильма с ID текущего. Импортёр назначает локальный ID и
сохраняет графику, шкалу и область исходного символа. Каждый размещённый
спрайт воспроизводится отдельно. Инициализаторы библиотеки выполняются
перед созданием экземпляра. Корневая шкала библиотеки сохраняет начальную
позицию.

## Воспроизведение фильма с общей библиотекой

Сохраните взаимное расположение файлов. Если в теге указано
`assets/tiles.swf`, разместите библиотеку в каталоге `assets` рядом с
`main.swf`. Разрешите по одной загрузке на каждый файл, включая главный SWF.

```sh
flashvm_player --loads 2 --once --mute main.swf
```

Для промежуточного SWF и отдельной библиотеки фигур укажите `--loads 3`.
Одна ссылка в импортирующем фильме загружается один раз. Плеер использует
настроенный файловый, сетевой или управляемый источник. Отсутствующий
экспорт, отказ источника или цикл приводят к ошибке импорта сцены. Встраиваемый
хост DisVM/Styx может предоставить свой источник через API.

## fvm_swf_set_library_reader

Подключите [flashvm/swf.h](../include/flashvm/swf.h) и библиотеку FlashVM.
Вызовите `fvm_swf_set_library_reader(context, base, reader, userdata)`
в потоке владельца контекста до импорта корня или дочернего SWF. `base`
содержит строку местоположения с завершающим нулём и копируется при
регистрации. Для источника со своим корнем допустима пустая строка.
`userdata` заимствуется до замены или уничтожения контекста. Нулевой
`reader` отключает чтение. Замена применяется к последующим импортам.

Колбэк получает местоположение импортирующего фильма `base`, ссылку
`reference` с завершающим нулём, обнулённый результат
[`FVM_SWFLibrarySource`](../include/flashvm/swf.h#L58) и `userdata`. Хост проверяет доступ и разрешает
путь или URL. При [`FVM_OK`](../include/flashvm/flashvm.h#L44) в результате указываются `bytes`, `size` и
непустой канонический `location`. Все три действуют до вызова
`release(release_userdata)`. Если указан `release`, импортёр вызывает
его один раз в потоке владельца, в том числе после ошибки. Для данных
в памяти можно дать буфер взаймы на время импорта.

Ошибки аргументов и повторный вход во время импорта возвращают
[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). Ошибка выделения памяти возвращает
[`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46). Ошибки чтения передаются вызывающей стороне.
Колбэк синхронный. Импорт завершается после получения и разбора библиотек.
Глубина ограничена 32 активными источниками. Суммарный размер распакованных
SWF ограничен настройкой контекста. Чтение библиотеки оставляет её главную
шкалу на начальной позиции.

В [swf_import_assets.cpp](../tests/swf_import_assets.cpp) показаны источник
в памяти, два независимых размещения, переэкспорт, освобождение при ошибке и
проверка цикла. Настольная проверка [import_assets.py](../frontend/tests/import_assets.py)
загружает библиотеку CWS с диска и выполняет скрипт спрайта в интерпретаторе
и автоматическом JIT. Сейчас поддерживаются визуальные символы. Внешние звуковые
словари и полная эквивалентность песочнице Flash Player остаются в плане.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `fvm_swf_set_library_reader` | function | [include/flashvm/swf.h:80](../include/flashvm/swf.h#L80) |
| `FVM_SWFLibrarySource` | struct | [include/flashvm/swf.h:58](../include/flashvm/swf.h#L58) |
<!-- source-links:end -->
