/* Copyright (c) 2026 bhgv
 * EN: Decode the retained frame and event blocks before entering AVM1.
 * RU: Декодировать сохранённые блоки кадров и событий перед входом в AVM1.
 */


/* [GC:] EN: Execute a rooted action string in context with clip as receiver.
 * Use any source range retained by the SWF importer. Return framing and
 * execution errors to the caller. Call on the context's owner thread.
 * RU: Выполнить удерживаемую строку действий в context с получателем clip.
 * Использовать сохранённую при импорте позицию. Передать ошибки формата
 * и выполнения вызывающему. Вызывать в потоке владельца контекста. */
FVM_Result execute_frame_block(FVM_Context *context, FVM_Object *clip, const FVM_Value &code)
{
    if (code.type != FVM_VALUE_STRING || !code.string)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!fvm_string_size(code))
    {
        return fvm_avm1_execute_block_receiver(context, 0, 0, clip);
    }
    fvm_detail::vector<unsigned char> bytes;
    const FVM_Result result = fvm_swf::load_block(code, FVM_MOVIECLIP_MAX_FRAME_ACTION_BYTES, bytes);
    if (result != FVM_OK)
    {
        return result;
    }
    const FVM_DebugOrigin origin = fvm_debug_block_origin(context, code);
    return fvm_avm1_execute_block_receiver(context, bytes.begin(), bytes.size(), clip, &origin);
}
