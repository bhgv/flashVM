// Copyright (c) 2026 bhgv
// EN: Encode a bounded fragment of a released stroke for UniBus.
// RU: Закодировать ограниченный фрагмент завершённого штриха для UniBus.


// EN: Stage at most 87 timed points within the old byte budget. Advance on credit.
// RU: Подготовить до 87 точек со временем в прежнем лимите байтов. Продвигаться по кредиту.
function queueDesktopInkSend() {
    desktopInkChunk = Math.min(Math.floor(957 / desktopInkStride), desktopInkCount - desktopInkSent);
    desktopWord = desktopInkDownX;
    desktopInkEncoded = _root.encodeDesktopWord();
    desktopInkXWord = desktopHexWord;
    desktopWord = desktopInkDownY;
    desktopInkEncoded = _root.encodeDesktopWord();
    desktopInkYWord = desktopHexWord;
    desktopWord = desktopInkSent;
    desktopInkEncoded = _root.encodeDesktopWord();
    desktopInkOffsetWord = desktopHexWord;
    desktopWord = desktopInkCount;
    desktopInkEncoded = _root.encodeDesktopWord();
    var data = desktopInkPoints.substr(desktopInkSent * desktopInkStride, desktopInkChunk * desktopInkStride);
    if (!desktopInkFormat.indexOf("v")) {
        data = desktopInkPoints;
    }
    desktopOutgoing = "fvd1:00000001000000010001002a" + desktopInkTicket + desktopInkXWord + desktopInkYWord
        + desktopInkSlot + desktopInkRevision + desktopInkOffsetWord + desktopHexWord + desktopInkFormat + data;
}
