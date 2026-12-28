# Собственный компилятор AS3: точная версия SWF

[English](README.md) · [Контракт C API](../../dvm_compile_as3_project_ex.ru.md)

[TargetDocument.as3](TargetDocument.as3) — документ MovieClip, вызывает
функцию из [answer.as3](answer.as3) и выводит 42. План
[TargetDocument.swlp](TargetDocument.swlp) задаёт два кадра с W-контуром
и размещением. Сервис компилирует реальные исходники своим Coco/R/FIR.
Вариант с resolver находит demo.answer из снимка; индекс отладчика
сверяется с результатом вызова без resolver.

Соберите C99-сервис согласно [инструкции](../../README.ru.md), включив
DVM_COMPILER_TESTS. Из его каталога сборки:

```sh
ctest -V -R '^disvm_as3_target$'
```

С линкером ZWS для проверки плеера соберите
flashvm_tests_avm2_zws из FlashVM с JIT и поддержкой образов,
запустите от корня репозитория (пути условные):

```sh
python3 disVM/compiler/tests_as3_target_playback.py --compiler build/disvm-compiler/disvm_as3_target --runner build/vm/flashvm_tests_avm2_zws
```

Тест создаёт временные SWF, сравнивает несжатые тела,
исполняет документ в интерпретаторе/JIT, проверяет кадры, trace,
GC и откат неверной загрузки. У сборки без кодировщика ZWS собственная
проверка отказа C API. Готовые SWF/ABC в Git не добавляются.

## Нативная 3D-геометрия своим компилятором

[GeometryDocument.as3](GeometryDocument.as3) импортирует `Vector3D`, создаёт две точки и использует полное имя `flash.geom.Matrix3D` без импорта. Матрица по умолчанию единичная; `transformVector` сохраняет координаты второй точки. Нативный `dotProduct` вычисляет `2×1 + 3×4 + 4×7 = 42`. Проверяется фактическая трасса, а не подставленная компилятором или тестом константа. Те же команды выше проверяют оба варианта оптимизации и все доступные кодировки. SWF 9 обязан вернуть диагностику исходника до поиска зависимости; SWF 10–13 допускают оба имени, реальный SWF 13 исполняется в двух режимах AVM2. Generic-векторы (`Vector.<T>`) и статическая проверка сигнатур членов этим примером не предоставляются. См. [контракт профиля](../../dvm_as3_native_profile_minimum.ru.md) и [связывание исходников](../../../../fir/v1/compiler/source_project.c).
