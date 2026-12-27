# Числовые параметры ShaderJob

[English](README.md) · [API плана](../../../doc/PBJ_NUMBER_PLAN.ru.md) · [Туториал C](../../embedding/pbj_number/README.ru.md)

[ShaderNumberMovie.as](ShaderNumberMovie.as) строит PBJ версии 1 из исходника. Объявляются int2, числовой bool и float2 _OutCoord; float- и int-банк используют один и тот же индекс регистра. Null восстанавливает исходное defaultValue. Задание преобразует целые только на выходе, возвращая четыре канала в Vector.<Number>.

## Сборка и запуск

Из корня репозитория с JIT-исполнителем тестов и закреплёнными импортами ASC Ruffle:

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
    --runner build/flashvm_tests_avm2_timeline --ruffle ruffle-asc \
    --swf-version 10 flashVM/examples/actionscript/swf10_shader_number/ShaderNumberMovie.as
```

[Ожидаемая трасса](ShaderNumberMovie.trace.txt) проверяет два пикселя, значения -32768/32767, сырой bool, исходные значения, точную арность и сохранение цели при ошибке диапазона/дроби. Все ABC и SWF генерируются временно. AS3-подмножество принимает только точные числовые signed16; преобразования за пределами этого подмножества ещё требуют исторического эталона. C API принимает точные signed32.
