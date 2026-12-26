# fvm_pbj_float_grid_run_sampled

[English](FVM_PBJ_FLOAT_GRID_RUN_SAMPLED.md) · [Руководство](PBJ_SAMPLE_PLAN.ru.md) · [Туториал](../examples/embedding/pbj_sample_plan/README.ru.md)

Заголовок: [flashvm/pbj_sample_plan.h](../include/flashvm/pbj_sample_plan.h).

Исполнить тот же неизменяемый план по конечной сетке. Точные количества и необязательные координатные ячейки соответствуют fvm_pbj_float_grid_run. Выборка и опрос бюджета имеют отдельные opaque. Completed считает записанные отсчёты; при сбое незаписанный остаток неизменен, для отката всего задания вызывающий подготавливает отдельную цель.

[Исходник](../src/capi/pbj_grid.c).
