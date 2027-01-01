# Copyright (c) 2027 bhgv
# EN: Forward validated viewer text on its existing named reply lane.
# RU: Передать проверенный текст просмотра через штатный канал ответа.


# EN: The owner holds the immutable snapshot until the final send. Count
# complete fragments before publishing success. Send the original k prefix
# separately so the receiver can discard it without copying a large tail.
# RU: Владелец удерживает неизменяемый снимок до последней отправки. До
# публикации успеха подсчитать порции. Префикс k отправить отдельно, чтобы
# получатель снял его без копирования большого хвоста.
textutf8(codec: Uibridge, port: ref RecordPort, bytes: array of byte)
{
    framing := load Unibus Unibus->PATH;
    if (framing == nil) {
        textsend(port, "!");
        return;
    }
    parts := 1;
    first := 0;
    for (; first < len bytes; first = viewerutf8end(bytes, first)) {
        parts++;
    }
    textsend(port, "k" + codec->hexword(0) + codec->hexword(0) +
        codec->hexword(0) + codec->hexword(0) + codec->hexword(parts));
    textsend(port, "k");
    for (first = 0; first < len bytes; ) {
        last := viewerutf8end(bytes, first);
        wire := framing->srecordpack(big Styxnamed->Text, bytes[first:last]);
        port.send(ref RecordMessage.Framed(textnamed->srecord(wire)));
        first = last;
    }
}
