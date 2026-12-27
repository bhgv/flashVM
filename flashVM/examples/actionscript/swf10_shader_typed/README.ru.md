# Типизированные временные регистры ShaderJob

[English](README.md) · [API плана](../../../doc/PBJ_FLOAT_PLAN.ru.md) · [Туториал C](../../embedding/pbj_typed/README.ru.md)

Программа Pixel Bender может хранить независимые временные float- и int-регистры. [ShaderTypedMovie.as](ShaderTypedMovie.as) записывает PBJ версии 1 в ByteArray (без бинарной фикстуры), сохраняя публичные параметры ShaderData и выход в профиле конечных float. Он преобразует четыре float в знаковые целые, переставляет каналы на месте и преобразует обратно. Булево преобразование считает конечное ненулевое значение истинным. Скалярные сравнения float и int помещают 0/1 в i0.r, который преобразуется обратно в каждый канал float-выхода.

## Сборка и запуск

Используйте [ASC-стенд](../../../tests/fixtures/avm2/swf10/run_asc_trace.py) с закреплёнными импортами Ruffle ASC и нативной тестовой сборкой FlashVM из корня репозитория:

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
    --runner build/flashvm_tests_avm2_timeline --ruffle ruffle-asc \
    --swf-version 10 flashVM/examples/actionscript/swf10_shader_typed/ShaderTypedMovie.as
```

[Ожидаемая трасса](ShaderTypedMovie.trace.txt) проверяет округление ±2.5, совмещение операндов, булево преобразование, четыре сравнения и неизменный выход при превышении диапазона signed32. Стенд компилирует временные SWF и проверяет интерпретатор и нативный JIT отдельно. Вариант SWF 9 обязан отвергнуть Shader API. Публичные int/bool-параметры и общая целочисленная арифметика не входят в этот срез; поведение исторического GPU не заявляется.
