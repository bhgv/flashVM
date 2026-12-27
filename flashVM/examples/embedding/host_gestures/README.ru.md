# Переносимый хост жестов C90

[English](README.md) · [API](../../../doc/AVM2_GESTURE_EVENTS.ru.md) · [Ролик из AS3](../../actionscript/swf10_host_gestures/README.ru.md)

[main.c](main.c) создаёт VM владельца и выбирает FP10.1, заявляет три синтетические возможности и явно доставляет шесть известных отсчётов. Явная доставка независима от деклараций и запроса Multitouch.

```sh
cmake --build . --target flashvm_examples_embedding_host_gestures_main
./flashvm_examples_embedding_host_gestures_main
./flashvm_examples_embedding_host_gestures_main --queued
./flashvm_examples_embedding_host_gestures_main /path/to/HostGestureMovie.swf
./flashvm_examples_embedding_host_gestures_main --queued /path/to/HostGestureMovie.swf
```

Соберите фильм из AS3 существующим ASC-раннером с экспортом; не добавляйте SWF в Git. Варианты без файла проверяют явный отказ при отсутствии фильма. Варианты с фильмом печатают трассу гостя и результат C (0 при успехе).

Вызовы только в потоке владельца VM. Адаптер ОС/DisVM распознаёт жесты и передаёт конечные координаты сцены и нормализованные значения AS3. FIFO копирует записи по значению. Пример не добавляет библиотек устройств и политик доступа AS3 к хосту.
