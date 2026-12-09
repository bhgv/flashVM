# Copyright (c) 2026 bhgv
# EN: Check attached rebuild errors against the retained debugger stop.
# RU: Проверка ошибок пересборки при сохранённой остановке подключённого отладчика.


# EN: Require the exact attempted source and position along with the same live stop.
# RU: Проверить точный снимок и координаты ошибки вместе с той же остановкой.
checkbuilderror(answer: Idedebug->Reply, path, source, stop: string)
{
    failed := answer.builderror;
    require(answer.status == Idedebug->Refused && !answer.reloaded && answer.watch != nil &&
        answer.watch.stop == stop && failed != nil && failed.path == path && string failed.source == source &&
        failed.line > 0 && failed.offset >= 0 && failed.length >= 0 && failed.note != nil,
        "invalid rebuild did not report its source and retain the stop: " + answer.source);
}
