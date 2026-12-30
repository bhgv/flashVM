# Кодек статуса PCM-очереди DQP1

[English](PCM_QUEUE.md) · [SDK](README.ru.md) · [Протокол провайдера](../../disVM/native/media/PLAYBACK_QUEUE.ru.md)

SDK на C99 разделяет строгий 40-байтовый little-endian формат статуса между
устройством и нативным клиентом. Позиционный I/O Styx не меняется.
Кодек не открывает файл, не выдаёт права и не передаёт звук.

- [styxrpc_pcm_queue_encode](reference/styxrpc_pcm_queue_encode.ru.md)
- [styxrpc_pcm_queue_decode](reference/styxrpc_pcm_queue_decode.ru.md)

См. исполняемый [wire-тест](../../disVM/native/media/tests/queue.c).
