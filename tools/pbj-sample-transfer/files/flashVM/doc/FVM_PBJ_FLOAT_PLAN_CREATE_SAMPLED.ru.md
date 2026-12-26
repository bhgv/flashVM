# fvm_pbj_float_plan_create_sampled

[English](FVM_PBJ_FLOAT_PLAN_CREATE_SAMPLED.md) · [Руководство](PBJ_SAMPLE_PLAN.ru.md) · [Туториал](../examples/embedding/pbj_sample_plan/README.ru.md)

Заголовок: [flashvm/pbj_sample_plan.h](../include/flashvm/pbj_sample_plan.h).

Построить неизменяемый план с объявлениями текстур версии 1 и командами nearest/linear. Число каналов назначения совпадает с объявлением текстуры, координаты инициализированы. При ошибке out и info неизменны. Освободить через fvm_pbj_float_plan_destroy после всех читателей.

[Исходник](../src/capi/pbj_float_plan.c).
