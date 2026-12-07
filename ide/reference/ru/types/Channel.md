# Channel

[English](../../en/types/Channel.md)

`new Channel([capacity])` создаёт безымянную очередь. При подключённой
службе Styx `send` передаёт значения и живые `ref` в одной S-записи UniBus.

`new Channel(token)` подключается к той же очереди в текущей сессии.
Передайте `port.token` участнику и дождитесь подключения перед закрытием
владельца. Ёмкость измеряется в сообщениях. Ноль или пропуск допускает рост
очереди. Закрытие последнего участника освобождает непрочитанные сообщения.

## Доступность

FlashVM 0.2013 в парной сессии и 0.2014 в [самостоятельном плеере со Styx SDK](../../../../flashVM/doc/STYX_RPC_LOCAL_CHANNELS.ru.md).
С 0.2015 обычная сборка Linux64 получает службу из исходников проекта. Создание
безымянного канала требует службы Styx. Для записи действует предел `L` UniBus 16 МиБ.

[Channel.pending](Channel.pending.md) · [Channel.ready](Channel.ready.md) · [Channel.waitDirections](Channel.waitDirections.md) · [Руководство по реализации](../../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.ru.md) · [Реализация](../../../../flashVM/src/capi/extensions_c.cpp)
