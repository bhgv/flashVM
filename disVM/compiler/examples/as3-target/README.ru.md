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

Сервис C проверяет точные SWF9–37 и независимое воспроизведение SWF13–37 во всех трёх форматах.
