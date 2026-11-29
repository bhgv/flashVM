// Copyright (c) 2026 bhgv
// EN: Rendezvous with Limbo on the already attached named channel.
// RU: Обменяться с Limbo в именованном канале уже подключённой сессии.


// EN: Exercise value and reference transfer over the same attached session.
// RU: Проверить передачу значений и ссылок в одной подключённой сессии.
function onEnterFrame() {
    if (!done) {
        var exchange = _root.namedExchange();
        done = true;
    }
}
