# Copyright (c) 2026 bhgv
# EN: Source fragment with a managed message and the producer's body.
# RU: Исходный фрагмент с управляемым сообщением и телом отправителя.
ChannelMessage: adt {
    text: string; # Managed rune string.
    count: int; # Second payload field uses a native cell.
};


# EN: Partially fill a buffer before transferring its companion reference.
# RU: Заполнить буфер перед передачей связанного ссылочного значения.
issue(messages: chan of ChannelMessage)
{
    message := ChannelMessage("Москва", 19);
    messages <-= message;
    broker <-= ref ChannelMessage(message.text, 23);
}
