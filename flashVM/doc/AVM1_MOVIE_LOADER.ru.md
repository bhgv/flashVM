# Загрузка клипа через MovieClipLoader

[English](AVM1_MOVIE_LOADER.md) · [Совместимость SWF 1–8](SWF8_ROADMAP.ru.md) · [XML и формы](AVM1_XML_DATA.ru.md)

В SWF 7 и 8 класс `MovieClipLoader` загружает ресурс в существующий
MovieClip. По событиям можно показать прогресс и обратиться к новому
содержимому после выполнения его первого кадра.

## Загрузить дочерний SWF

Положите `child.swf` рядом с родительским файлом. У дочернего фильма должен
быть хотя бы один кадр. Поместите этот ActionScript на родительскую шкалу.

```actionscript
var target = this.createEmptyMovieClip("preview", this.getNextHighestDepth());
this.createTextField("loadStatus", this.getNextHighestDepth(), 8, 8, 220, 24);
this.loadStatus.background = true;
var loader = new MovieClipLoader();
var listener = {};
listener.onLoadProgress = function(clip, loaded, total) {
    clip._parent.loadStatus.text = loaded + " / " + total;
};
listener.onLoadInit = function(clip) {
    clip._parent.loadStatus.text = clip._name + " initialized";
};
listener.onLoadError = function(clip, code, httpStatus) {
    clip._parent.loadStatus.text = code;
};
loader.addListener(listener);
if (!loader.loadClip("child.swf", target)) {
    this.loadStatus.text = "Request declined";
}
```

Запустите `flashvm_player --loads 4 parent.swf`. Текстовое поле над клипом
показывает прогресс. Когда выполняется первый кадр, в поле появляется
`preview initialized`. Результат true у `loadClip()` подтверждает приём запроса.
Слушатель получает тот же объект клипа, внутри которого заменилось содержимое.

Параметры запроса из URL становятся строковыми переменными загруженного
клипа. Например, `child.swf?label=First+clip` присваивает `target.label`
строку `First clip` до `onLoadComplete` и первого кадра. Пробелы в URL
можно записать знаком плюс или процентным кодом.

`onLoadStart(clip)` сообщает о начале обработки.
`onLoadProgress(clip, loaded, total)` передаёт количество байтов.
Настольный поставщик сообщает нулевой общий размер, пока размер неизвестен.
`getProgress(clip)` возвращает новый объект с `bytesLoaded` и `bytesTotal`.
`onLoadComplete(clip, httpStatus)` следует за установкой ресурса.
`onLoadInit(clip)` выполняется после первого кадра и запуска его дочерних шкал.
Ошибка передачи или импорта вызывает `onLoadError(clip, code, httpStatus)`.
В SWF 8 встроенные поставщики HTTP передают статус ответа. Ноль означает
локальную загрузку или недоступный статус. Слушателем может быть и сам
загрузчик.

`loader.unloadClip(target)` очищает клип и отменяет ожидающую загрузку.
`loader.removeListener(listener)` удаляет слушателя, когда он больше не
нужен. Цель можно задать экземпляром MovieClip, путём относительно области
вызова или номером уровня.

## Загрузка на нумерованный уровень

Передайте целое неотрицательное число для выбора уровня сцены. Например,
`loader.loadClip("overlay.swf", 7)` загружает `_level7`. Текущий кадр может
продолжаться, пока запрос в очереди. Новый уровень доступен с события
`onLoadStart`. События и `getProgress(7)` относятся к тому же уровню, на
котором работает загруженный SWF. В нём `_root` указывает на сам уровень, а
`_parent` имеет значение undefined. Уровни с большими номерами рисуются
поверх меньших. Шкала каждого уровня продвигается с частотой кадров сцены.

Строковая цель, например `"_level7"`, включает навигацию по уровням без
событий MovieClipLoader. Вызовите `unloadClip(7)` или
`unloadClip("_level7")`, чтобы снять этот уровень. Остальные уровни сохраняют
своё содержимое. Числовая цель загрузчика работает независимо от функции
`loadMovieNum()`.
[Справочник ActionScript 2.0](https://open-flash.github.io/mirrors/as2-language-reference/MovieClipLoader.html)

## Настольный поставщик и встраивание

Настольный плеер разрешает относительные URL от исходного SWF и использует
общий лимит загрузок. В сборке с фоновым поставщиком `--async-loads` включает
фоновую загрузку HTTP. Рабочий поток получает байты, поток-владелец заменяет
содержимое и доставляет события между операциями VM. Поддерживаемые форматы
изображений зависят от декодеров сборки.

Встраиваемое приложение может [зарегистрировать очередь](FVM_AVM1_SET_MOVIE_REQUEST.ru.md)
и [доставлять события загрузки](FVM_AVM1_MOVIE_LOAD_EVENT.ru.md).
За время жизни передачи и её отмену отвечает хост. Поддерживаются
настольный поставщик и публичный интерфейс хоста.

[Класс VM](../src/standard/movie_loader.cpp) · [Проверка плеера](../frontend/tests/movie_loader_class.py)
