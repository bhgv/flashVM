# Точная цель SWF из Limbo и IDE Dis

[English](README.md) · [Интерфейс Fircompiler](../../../../disVM/module/fircompiler.m) · [Сервис IDE](../../../COMPILER-SERVICE.ru.md) · [C99 API](../../../../disVM/compiler/dvm_compile_as3_project_ex.ru.md)

[Пример](main.b) собирает документ и его двухкадровый вариант SWLP1.
Используется собственный компилятор Coco/R/FIR. Зависимость либо находится
через **VFS вызывающего Dis** в смонтированном архиве исходников, либо
поступает снимком из редактора. Результаты и индексы выбранных исходников
должны быть побайтно одинаковы.

## Выбор цели

Приложение Limbo загружает необязательный native compiler:

```limbo
native := load Fircompiler Fircompiler->PATH;
if (native == nil) {
    raise "compiler unavailable";
}
if (native->targetavailable(13, Fircompiler->Zws)) {
    (stage, movie, sources, message, nil, nil, nil, nil, nil, nil) :=
        native->compileprojecttarget(1, Fircompiler->ListSources, 13,
            Fircompiler->Zws, body, path, inputs);
    # Examine stage before consuming movie/sources. / Проверить stage.
}
```

Здесь body — снимок байтов исходника, path — его логическое имя,
inputs — массив именованных снимков. Debug=1 включает отладку без
оптимизации; debug=2 — отладку авторских сцен; debug=3 — индекс
выбранных путей. Debug=0 — обычная сборка без индекса.
Прежний compileproject автоматически выбирает SWF9 или SWF10 и CWS.

Worker с привязкой к ревизии сохраняет структуру Request:
`compiler->as3target(13, Fircompiler->Zws, Fircompiler->ListSources)`
возвращает значение target для Build на AS3. Неверный кортеж даёт -1.
Приём результата по билету и ревизии остаётся прежним. Версия не
определяется по расширению имени или смене заголовка готового файла.

## Сборка и запуск

Соберите согласованные SDK средствами CMake 3.10 согласно
[сервису C99](../../../../disVM/compiler/README.ru.md).
Настройте disVM/runtime с DVM_RUNTIME_COMPILER=ON и четырьмя путями
DVM_COMPILER_FIR/SWL_INCLUDE/LIB. Обычная цель disvm собирает одинаковые
интерфейсы native runtime и модуль Limbo. Соберите flashvm_tests_avm2_zws
с JIT и кодеками изображений согласно
[примеру компилятора](../../../../disVM/compiler/examples/as3-target/README.ru.md).
Из корня репозитория (уточнить пути сборок):

```sh
python3 disVM/runtime/test_as3_target.py --runtime build/disvm/disvm --runner build/vm/flashvm_tests_avm2_zws --zws ON
```

Для runtime со сборкой SWL без ZWS укажите --zws OFF.
Скрипт создаёт временный архив, использует оба режима Dis, проверяет
недопустимые native-cell, сохранение результата, старый API, точные
версии/форматы, для SDK ON проигрывает SWF13–27 обоими движками FlashVM.
Бинарные файлы в Git не попадают. Выбор контейнера не означает наличия
всех классов и членов указанного Player. Графический выбор версии
и версионный каталог API — отдельные работы.
