/* Copyright (c) 2026 bhgv
 * EN: Send framed GET and POST requests on an open native HTTP transport.
 * RU: Отправка запросов GET и POST с заголовками в открытом нативном HTTP-транспорте.
 */


/* EN: Keep retrying partial writes until the counted input is sent or the connection fails.
 * RU: Продолжить частичную отправку до передачи всех байтов или ошибки соединения. */
static int http_send_all(FVM_SocketReader *reader, const void *input, size_t remaining)
{
    const unsigned char *bytes = (const unsigned char *)input;
    while (remaining)
    {
        size_t sent = 0;
        if (!http_send(reader, bytes, remaining, &sent) || !sent)
        {
            return 0;
        }
        bytes += sent;
        remaining -= sent;
    }
    return 1;
}


/* EN: Construct host-owned framing and stream a validated POST body or an ordinary GET.
 * RU: Сформировать служебные заголовки и отправить проверенное тело POST или обычный GET. */
static int http_request(FVM_SocketReader *reader, const FVM_SocketURL *url, const FVM_AVM1DataRequestInfo *post)
{
    char text[FVM_DESKTOP_MAX_LOCATION * 2 + FVM_SOCKET_REQUEST_OVERHEAD];
    unsigned int i;
    strcpy(text, post ? "POST " : "GET ");
    strcat(text, url->target);
    strcat(text, " HTTP/1.1\r\nHost: ");
    strcat(text, url->authority);
    strcat(text, "\r\nConnection: close\r\nAccept-Encoding: identity\r\n");
    if (!post)
    {
        strcat(text, "\r\n");
        return http_send_all(reader, text, strlen(text));
    }
    if (!http_send_all(reader, text, strlen(text)))
    {
        return 0;
    }
    for (i = 0; i < post->header_count; ++i)
    {
        const FVM_AVM1DataHeader *header = &post->headers[i];
        if (!http_send_all(reader, header->name, strlen(header->name)) || !http_send_all(reader, ": ", 2) ||
            !http_send_all(reader, header->value, strlen(header->value)) || !http_send_all(reader, "\r\n", 2))
        {
            return 0;
        }
    }
    sprintf(text, "Content-Length: %lu\r\n\r\n", (unsigned long)post->body_size);
    return http_send_all(reader, text, strlen(text)) && http_send_all(reader, post->body, post->body_size);
}
