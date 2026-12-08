/* Copyright (c) 2026 bhgv
 * EN: Materialize validated detached pixels on the IDE's own VM.
 * RU: Преобразовать проверенные пиксели снимка в растр VM редактора.
 */


/* EN: Inflate bounded RGBA from hex onto the supplied editor handle.
 * RU: Распаковать RGBA из hex в переданный дескриптор редактора. */
FVM_Result scene_image(FVM_Context *owner, FVM_Object *, unsigned argc, const FVM_Value *args, FVM_Value *out, void *)
{
    fvm_value_boolean(out, false);
    if (argc != 4 || args[0].type != FVM_VALUE_OBJECT || args[1].type != FVM_VALUE_NUMBER ||
        args[2].type != FVM_VALUE_NUMBER || !(args[1].number >= 1 && args[1].number <= 512) ||
        !(args[2].number >= 1 && args[2].number <= 512))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const unsigned width = (unsigned)args[1].number;
    const unsigned height = (unsigned)args[2].number;
    const size_t size = (size_t)width * height * 4U;
    fvm_detail::vector<unsigned char> pixels, packed;
    try
    {
        if (width != args[1].number || height != args[2].number ||
            !fvm_paired_hex_bytes(args[3], compressBound(size), packed) || packed.empty())
        {
            return FVM_INVALID_ARGUMENT;
        }
        pixels.resize(size);
        uLongf unpacked = size;
        if (uncompress(pixels.begin(), &unpacked, packed.begin(), packed.size()) != Z_OK || unpacked != size)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const FVM_Result result = fvm_paired_movie_pixels(owner, args[0].object, width, height, pixels);
    fvm_value_boolean(out, result == FVM_OK);
    return result;
}
