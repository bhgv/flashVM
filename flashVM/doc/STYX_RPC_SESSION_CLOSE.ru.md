# fvm_styxrpc_session_close

[English](STYX_RPC_SESSION_CLOSE.md) · [Заголовок](../include/flashvm/styxrpc_session.h) · [Исходник](../src/styxrpc/session.c) · [Привязка](STYX_RPC_SESSION.ru.md)

`void fvm_styxrpc_session_close(FVM_StyxRpcSession *binding);`

Вызовите в потоке владельца FlashVM между вызовами методов. Функция
отключает объект сессии AS. Клиент Styx и встречный
реестр остаются во владении хоста, который может закрыть их после возврата.
Храните привязку до последней вызываемой ссылки на связанный объект AS.
NULL и повторное закрытие допустимы. Привязка регистрируется один раз.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_styxrpc_session_close` | function | [include/flashvm/styxrpc_session.h:36](../include/flashvm/styxrpc_session.h#L36) |
| `FVM_StyxRpcSession` | struct | [include/flashvm/styxrpc_session.h:18](../include/flashvm/styxrpc_session.h#L18) |
<!-- source-links:end -->
