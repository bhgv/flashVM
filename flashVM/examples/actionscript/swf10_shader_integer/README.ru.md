# Проверенная целая арифметика ShaderJob

[English](README.md) · [API плана](../../../doc/PBJ_FLOAT_PLAN.ru.md) · [Туториал C](../../embedding/pbj_integer/README.ru.md)

[ShaderIntegerMovie.as](ShaderIntegerMovie.as) формирует PBJ версии 1 непосредственно в ByteArray. Целый банк выполняет знаковое деление и остаток (усечение к нулю), умножение и сложение. Второй шейдер проверяет историческое побитовое НЕ, тождество I2B, нулевой B2F и логическое И. Третий шейдер намеренно переполняет signed32 при сложении; прежний результат должен сохраниться.

## Сборка и запуск

Из корня репозитория запустите проверку с `native-as3-movie` и тестовым раннером AVM2 с JIT. Скрипт собирает SWF 10 с оптимизацией FIR и без неё.

```sh
bash external/tests/network-pbj.sh build/native-as3/native-as3-movie \
    build/flashvm_tests_avm2_timeline \
    flashVM/examples/actionscript/swf10_shader_integer/ShaderIntegerMovie.as
```

[Ожидаемая трасса](ShaderIntegerMovie.trace.txt) проверяет интерпретатор и нативный JIT отдельно. Сгенерированные ABC и SWF временные. Отказ при переполнении — поведение конечного CPU-профиля, а не утверждение об историческом GPU. Публичные int/bool-параметры и оставшиеся логические операции пока не реализованы.
