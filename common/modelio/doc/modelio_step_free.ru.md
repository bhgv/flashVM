# modelio_step_free

[English](modelio_step_free.md) · [ModelIO](../README.ru.md) · [Заголовок](../include/modelio/step.h)

```c
void modelio_step_free(void *buffer);
```

Цель `modelio_step`. Освобождает собственный буфер успешного
[modelio_step_transcode](modelio_step_transcode.ru.md). NULL — пустая операция;
не передавать чужой аллокатор, заимствованный вход и освобождённый результат.
Статуса нет, результат после вызова недействителен. Освобождать только по
завершении работы всех потребителей: функция не управляет их синхронизацией.
