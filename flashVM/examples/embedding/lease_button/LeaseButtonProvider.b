# Copyright (c) 2026 bhgv
# EN: A separate Dis provider for the AS3 button. The host publishes only next;
#     no AS3 objects, C addresses or UI operations cross the session.
# RU: Отдельный провайдер Dis для кнопки AS3. Хост публикует только next;
#     объекты AS3, адреса C и операции UI через сессию не передаются.
implement LeaseButtonProvider;

LeaseButtonProvider: module {
    # EN: Export contract: one signed Limbo int in, one int out.
    # RU: Контракт экспорта: одно знаковое целое Limbo int на входе и выходе.
    next: fn(n: int): int;
};


# EN: Increment n and return its value through the scalar adapter.
#     Reject zero to demonstrate a remote failure. No retained state or I/O.
# RU: Увеличить n и вернуть значение через скалярный адаптер.
#     Отклонить ноль для демонстрации удалённой ошибки. Без состояния и I/O.
next(n: int): int
{
    if (n == 0) {
        raise "zero rejected by Dis";
    }
    return n + 1;
}
