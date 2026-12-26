# fvm_pbj_float_plan_run_sampled

[English](FVM_PBJ_FLOAT_PLAN_RUN_SAMPLED.md) · [Руководство](PBJ_SAMPLE_PLAN.ru.md) · [Туториал](../examples/embedding/pbj_sample_plan/README.ru.md)

Заголовок: [flashvm/pbj_sample_plan.h](../include/flashvm/pbj_sample_plan.h).

Выполнить один конечный float-отсчёт со счётными входом и выходом. Текстурный план требует функцию выборки хоста, получающую индекс, фильтр, координаты и точное число каналов. Вернуть FVM_OK только после заполнения конечных значений; ошибки передаются, результат неизменен. Без вызовов AS и общих регистров.

[Исходник](../src/capi/pbj_float_eval.c).
