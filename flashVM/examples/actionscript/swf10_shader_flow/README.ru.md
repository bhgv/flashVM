# Структурные условия в ShaderJob

[English](README.md) · [API плана](../../../doc/PBJ_FLOAT_PLAN.ru.md) · [Туториал C](../../embedding/pbj_flow/README.ru.md)

[ShaderFlowMovie.as](ShaderFlowMovie.as) формирует программу PBJ версии 1 непосредственно в ByteArray. Первый float-вход преобразуется в регистр условия i0.r, два оставшихся (7, 9) — варианты выбора. IF/ELSE/ENDIF записывают первый канал выхода, SELECT — второй. IF проверяет ненулевое значение, SELECT — равенство единице. Пример меняет только условие и проверяет оба результата. Вторая программа заполняет подтверждённые неиспользуемые байты IF, ELSE, ENDIF, SELECT и MOV значением 0x9d; оба результата должны совпадать. Также проверяет, что деление на ноль в пропущенной ветви не исполняется, а выполнение той же ошибочной ветви сохраняет предыдущий результат.

## Сборка и запуск

Из корня репозитория, с нативным тестовым раннером с JIT и закреплёнными импортами Ruffle ASC:

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
    --runner build/flashvm_tests_avm2_timeline --ruffle ruffle-asc \
    --swf-version 10 flashVM/examples/actionscript/swf10_shader_flow/ShaderFlowMovie.as
```

[Ожидаемая трасса](ShaderFlowMovie.trace.txt) проверяется отдельно в интерпретаторе и JIT. SWF и ABC — временные файлы, не хранятся в Git. Переходы байткода идут только вперёд; циклы и полная историческая точность GPU не заявлены.
