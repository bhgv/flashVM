# Copyright (c) 2026 bhgv
# EN: Exchange messages with the pane, layout, registry, clipboard and presentation.
# RU: Обмениваться сообщениями с окнами, раскладкой, реестром, буфером и представлением.


# EN: Send operation, text and optional event to the borrowed pane owner. Wait for its reply.
# RU: Передать operation, text и необязательное event владельцу окна по owner. Дождаться ответа.
panecall(owner: chan of Idedeskpane->Request, operation: int, text: string,
         event: ref Uibridge->Message): Idedeskpane->Reply
{
    replies := chan of Idedeskpane->Reply;
    owner <-= Idedeskpane->Request(1, operation, text, event, nil, replies);
    return <-replies;
}


# EN: Tell owner it lost focus through panes, using codec's event kind. Wait for the owner's reply.
# RU: Передать owner через panes событие потери фокуса из codec. Дождаться ответа владельца окна.
panefocuslost(owner: chan of Idedeskpane->Request, panes: Idedeskpane, codec: Uibridge)
{
    panecall(owner, panes->Input, "", ref Uibridge->Message(codec->Focus, 0, 0, 0, 0, 0, ""));
}


# EN: Send operation for document and family at revision to owner. Wait for its MDI reply.
# RU: Передать operation для document и family при revision по owner. Дождаться ответа MDI.
mdicall(owner: chan of Idemdi->Request, revision, operation, document, family: int): Idemdi->Reply
{
    replies := chan of Idemdi->Reply;
    owner <-= Idemdi->Request(1, revision, operation, document, 0, family, replies);
    return <-replies;
}


# EN: Send operation at revision to the MDI owner for document, container and family. Wait for the reply.
# RU: Передать operation при revision владельцу MDI для document, container и family. Дождаться ответа.
mdigroupcall(owner: chan of Idemdi->Request, revision, operation, document, container, family: int): Idemdi->Reply
{
    replies := chan of Idemdi->Reply;
    owner <-= Idemdi->Request(1, revision, operation, document, container, family, replies);
    return <-replies;
}


# EN: Send a copy of request to the layout owner and wait for its reply.
# RU: Передать копию request владельцу раскладки по owner и дождаться ответа.
deskcall(owner: chan of Idedesktop->Request, request: Idedesktop->Request): Idedesktop->Reply
{
    request.reply = chan of Idedesktop->Reply;
    owner <-= request;
    return <-request.reply;
}


# EN: Send clipboard operation and text to owner. expected guards writes. Wait for acknowledgement.
# RU: Передать operation и text владельцу буфера по owner. expected проверяет запись. Дождаться ответа.
clipcall(owner: chan of Idedeskclip->Request, operation, expected: int, text: string): Idedeskclip->Reply
{
    replies := chan of Idedeskclip->Reply;
    owner <-= Idedeskclip->Request(1, operation, expected, text, replies);
    return <-replies;
}


# EN: Encode code, flags, first, last and text via codec. Raise on invalid data and wait for output to receive it.
# RU: Закодировать code, flags, first, last и text через codec. При ошибке вызвать исключение, иначе дождаться приёма в output.
send(codec: Uibridge, output: chan of array of byte, code, flags, first, last: int, text: string)
{
    (valid, wire) := codec->encode(ref Uibridge->Message(codec->View, 0, code, flags, first, last, text));
    if (!valid) {
        raise "fail: desktop scene encoding";
    }
    output <-= wire;
}
