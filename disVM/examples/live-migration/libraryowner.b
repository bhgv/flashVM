# Copyright (c) 2026 bhgv
# EN: A mounted Styx library with a typed scalar interface.
# RU: Смонтированная библиотека Styx с типизированным скалярным интерфейсом.
implement Compute;
include "compute.m";

# EN: Map a test argument to a deterministic response for both delegated callers.
# RU: Вернуть детерминированный ответ для обоих выданных клиентов.
compute(value: Scalar): Scalar
{
    return value * 3 + 5;
}
