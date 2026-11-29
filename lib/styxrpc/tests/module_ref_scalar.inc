/* Copyright (c) 2026 bhgv
 * EN: Check typed scalar framing and serve a counted string over a real C publication.
 * RU: Проверять скалярный формат и обслуживать строку с длиной в публикации C.
 */


typedef struct ScalarText
{
    unsigned char value[16]; /* Whole encoded string in owner storage. */
    size_t size;             /* Meaningful bytes in value. */
} ScalarText;


/* EN: Validate exact big flags, width and the refusal of an unknown kind.
 * RU: Проверить точные флаги big, ширину и отказ для неизвестного типа. */
static int typed_wire(void)
{
    const unsigned char scope[STYXRPC_MODULE_REF_SCOPE_SIZE] = {0xb4};
    StyxRpcModuleRef original = {COUNTER_QID, STYXRPC_MODULE_REF_FORWARD, 1, COUNTER_PATH, STYXRPC_MODULE_REF_BIG};
    StyxRpcModuleRef decoded = {0};
    unsigned char frame[STYXRPC_MODULE_REF_WIRE_MAX];
    const unsigned char value[] = {0x80, 0, 0, 0, 0, 0, 0, 0};
    size_t size = styxrpc_module_ref_encode(&original, scope, frame, sizeof(frame));
    int ok = size && frame[3] == 5 && styxrpc_module_ref_decode(frame, size, scope, &decoded) &&
        decoded.kind == STYXRPC_MODULE_REF_BIG && decoded.node == COUNTER_QID &&
        styxrpc_module_ref_value_size(decoded.kind) == sizeof(value) &&
        styxrpc_module_ref_value_valid(decoded.kind, value, sizeof(value)) &&
        !styxrpc_module_ref_value_valid(decoded.kind, value, sizeof(value) - 1);
    frame[3] |= 0x80;
    return ok && !styxrpc_module_ref_decode(frame, size, scope, &decoded) && decoded.kind == STYXRPC_MODULE_REF_BIG;
}


/* EN: Copy the current owner's counted bytes into the read callback buffer.
 * RU: Скопировать текущие байты владельца в буфер колбэка чтения. */
static int text_get(void *state, void *out, size_t capacity, size_t *used)
{
    const ScalarText *text = state;
    if (text->size > capacity)
    {
        return 0;
    }
    memcpy(out, text->value, text->size);
    *used = text->size;
    return 1;
}


/* EN: Store a checked text within the fixture's capacity.
 * RU: Сохранить проверенную строку в пределах буфера проверки. */
static int text_set(void *state, const void *bytes, size_t size)
{
    ScalarText *text = state;
    if (size > sizeof(text->value))
    {
        return 0;
    }
    memcpy(text->value, bytes, size);
    text->size = size;
    return 1;
}


/* EN: Capture a C-issued string through a real mount and adopt its exact Qid again.
 * RU: Захватить строку от C через реальный mount и повторно принять по точному Qid. */
static int typed_roundtrip(StyxClient *client)
{
    const unsigned char scope[STYXRPC_MODULE_REF_SCOPE_SIZE] = {0x61};
    const unsigned char path[] = LABEL_PATH;
    unsigned char command[sizeof(path) + 2] = {STYXRPC_REF_PORT_CAPTURE_TYPED, 1, STYXRPC_MODULE_REF_STRING};
    const unsigned char initial[] = {STYXRPC_NAMED_TEXT, 0, 2, 0xc3, 0xa9};
    const unsigned char invalid[] = {STYXRPC_NAMED_TEXT, 0, 2, 0xc0, 0xaf};
    const unsigned char replacement[] = {STYXRPC_NAMED_NULL, 0, 0};
    memcpy(command + 3, path, sizeof(path) - 1);
    StyxRpcModuleRefPort *source = styxrpc_module_ref_port_open(client, STYXRPC_MODULE_REF_FORWARD, scope);
    StyxRpcModuleRefPort *target = styxrpc_module_ref_port_open(client, STYXRPC_MODULE_REF_FORWARD, scope);
    unsigned char adopt[2 + STYXRPC_MODULE_REF_WIRE_MAX] = {STYXRPC_REF_PORT_ADOPT};
    unsigned char data[STYXRPC_MODULE_REF_STRING_SIZE];
    size_t length = 0, used = 0;
    int good = source && target && styxrpc_module_ref_port_write(source, 0, command, sizeof(command)) == STYXRPC_IO_OK &&
        styxrpc_module_ref_port_read(source, 0, data, sizeof(data), &used) == STYXRPC_IO_OK &&
        used == sizeof(initial) && !memcmp(data, initial, sizeof(initial)) &&
        styxrpc_module_ref_port_read(source, STYXRPC_REF_PORT_FRAME, adopt + 1, sizeof(adopt) - 1, &length) == STYXRPC_IO_OK &&
        styxrpc_module_ref_port_write(target, 0, adopt, length + 1) == STYXRPC_IO_OK &&
        styxrpc_module_ref_port_write(target, 0, invalid, sizeof(invalid)) != STYXRPC_IO_OK &&
        styxrpc_module_ref_port_write(target, 0, replacement, sizeof(replacement)) == STYXRPC_IO_OK &&
        styxrpc_module_ref_port_read(source, 0, data, sizeof(data), &used) == STYXRPC_IO_OK &&
        used == sizeof(replacement) && !memcmp(data, replacement, sizeof(replacement));
    styxrpc_module_ref_port_close(target);
    styxrpc_module_ref_port_close(source);
    return good;
}
