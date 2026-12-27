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

[Ожидаемая трасса](ShaderNumberMovie.trace.txt) проверяет два пикселя, значения -32768/32767, сырой bool, усечение дробей, короткий/пустой/разреженный Array, игнорирование даже нечисловых ячеек лишнего хвоста, замену и восстановление дескриптора, атомарный отказ при ошибке диапазона, типа, явной ячейке null и NaN. Сравните результат до и после каждого задания: четвёртый канал остаётся независимой координатой x. Все ABC и SWF генерируются временно. Исторические преобразования за диапазоном и неконечных значений остаются открытыми; C API принимает точные signed32.

Вторая программа объявляет два bool2, вычисляет XOR в первом регистре,
переводит результат B2I в int2 и затем I2F во float2. Проверяются два
набора параметров, повторное использование задания и атомарный отказ
при неканоническом втором канале. Строки `boolean xor`, `boolean updated`
и `boolean rejected` показывают содержимое обоих отсчётов. Это явный
[конечный CPU-профиль](../../../doc/PBJ_FLOAT_PLAN.ru.md), не эталон
исторического GPU для произвольных сырых значений bool.
