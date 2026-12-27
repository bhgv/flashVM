/* Copyright (c) 2026 bhgv
 * EN: Paragraph decoding, bidirectional and script analysis.
 * RU: Декодирование абзаца, анализ bidi и письменности.
 * Included by text_layout_c.cpp / Включается в text_layout_c.cpp.
 */


/* EN: Unique native shaping run ownership. RU: Единоличное владение шейпингом. */
struct RunOwner
{
    FVM_TextRun *value; /* Owned native run / Свой нативный диапазон. */


    /* EN: Empty owner. RU: Пустой владелец. */
    RunOwner() : value(0)
    {
    }


    /* EN: Destroy the run. RU: Освободить диапазон. */
    ~RunOwner()
    {
        fvm_text_run_destroy(value);
    }

  private:

    /* Run Owner. */
    RunOwner(const RunOwner &);
    RunOwner &operator=(const RunOwner &);
};


/* EN: Unique temporary layout ownership. RU: Владение временной раскладкой. */
struct LayoutOwner
{
    FVM_TextLayout *value; /* Owned layout / Своя раскладка. */


    /* EN: Empty owner. RU: Пустой владелец. */
    LayoutOwner() : value(0)
    {
    }


    /* EN: Discard unfinished layout. RU: Удалить незавершённую раскладку. */
    ~LayoutOwner()
    {
        delete value;
    }

  private:

    /* Initialize Layout Owner and its owned state. */
    LayoutOwner(const LayoutOwner &);
    LayoutOwner &operator=(const LayoutOwner &);
};



/* EN: Per-scalar paragraph properties computed before wrapping.
 * RU: Свойства скаляров абзаца, вычисленные до переноса. */
struct Paragraph
{
    fvm_detail::vector<FriBidiChar> chars;  /* Scalars / Скаляры. */
    fvm_detail::vector<FriBidiCharType> types; /* Bidi types / Типы bidi. */
    fvm_detail::vector<FriBidiLevel> levels; /* Levels / Уровни. */
    fvm_detail::vector<hb_script_t> scripts; /* Scripts / Письменности. */
    fvm_detail::vector<size_t> bytes; /* Scalar-to-byte map / Байты скаляров. */
    fvm_detail::vector<const FVM_TextLayoutFaceSpan *> faces; /* Borrowed face per scalar / Заимствованный шрифт скаляра. */
    FriBidiParType base; /* Base direction / Основное направление. */
};

#include "text_layout_faces.inc"


/* EN: Test mandatory separator c. RU: Проверить обязательный разделитель c. */
static bool separator(unsigned int c)
{
    return fvm_text_layout_separator(c);
}

/* Strict decoder: rejects overlong sequences, surrogates and truncated scalars.
 * Byte boundaries are retained, never inferred from shaped glyph counts. */


/* EN: Decode size UTF-8 bytes from text into scratch chars and byte offsets.
 * tabs permits U+0009; invalid input or limit returns an error.
 * RU: Декодировать size байтов UTF-8 из text во временные chars и bytes.
 * tabs разрешает U+0009; неверный ввод или предел дают ошибку. */
static FVM_Result decode(
    const char *text, size_t size, fvm_detail::vector<FriBidiChar> &chars, fvm_detail::vector<size_t> &bytes, bool tabs)
{
    if ((!text && size) || size > 16384)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const unsigned char *input = (const unsigned char *)text;
    for (size_t i = 0; i < size;)
    {
        bytes.push_back(i);
        unsigned int c = input[i++], following = 0, minimum = 0;
        if (c >= 0xc2 && c <= 0xdf)
        {
            c &= 31;
            following = 1;
            minimum = 0x80;
        }
        else if (c >= 0xe0 && c <= 0xef)
        {
            c &= 15;
            following = 2;
            minimum = 0x800;
        }
        else if (c >= 0xf0 && c <= 0xf4)
        {
            c &= 7;
            following = 3;
            minimum = 0x10000;
        }
        else if (c >= 0x80)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (following > size - i)
        {
            return FVM_INVALID_ARGUMENT;
        }
        for (unsigned int n = 0; n < following; ++n)
        {
            unsigned int b = input[i++];
            if ((b & 0xc0) != 0x80)
            {
                return FVM_INVALID_ARGUMENT;
            }
            c = (c << 6) | (b & 63);
        }
        if (c < minimum || c > 0x10ffff || (c >= 0xd800 && c <= 0xdfff))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if ((c == FVM_TEXT_LAYOUT_TAB && !tabs) || c == 0xad)
        {
            return FVM_UNSUPPORTED;
        }
        if (chars.size() == 4096)
        {
            return FVM_UNSUPPORTED;
        }
        chars.push_back(c);
    }
    bytes.push_back(size);
    return FVM_OK;
}


/* EN: Test unresolved script class. RU: Проверить неопределённую письменность. */
static bool weak_script(hb_script_t script)
{
    return script == HB_SCRIPT_COMMON || script == HB_SCRIPT_INHERITED || script == HB_SCRIPT_UNKNOWN;
}


/* Initialize paragraph. */
static FVM_Result paragraph_init(Paragraph &p,
                                 const fvm_detail::vector<FriBidiChar> &chars,
                                 const fvm_detail::vector<size_t> &bytes,
                                 size_t start,
                                 size_t end,
                                 FVM_TextDirection direction)
{
    size_t count = end - start;

    /* Computation / Вычисление и обновление состояния. */
    p.chars.resize(count);
    p.types.resize(count);
    p.levels.resize(count);
    p.scripts.resize(count);
    p.bytes.resize(count + 1);

    /* Initialization / Инициализация локального состояния. */
    hb_unicode_funcs_t *unicode = hb_unicode_funcs_get_default();
    hb_script_t previous = HB_SCRIPT_COMMON;
    for (size_t i = 0; i < count; ++i)
    {
        p.chars[i] = chars[start + i];
        p.bytes[i] = bytes[start + i];
        hb_script_t script = hb_unicode_script(unicode, p.chars[i]);
        if (weak_script(script))
        {
            script = previous;
        }
        else
        {
            previous = script;
        }
        p.scripts[i] = script;
    }
    /* Leading neutrals inherit the following script. Interior neutrals keep the
     * preceding one. Bidi levels still split numbers and opposite-direction runs. */
    hb_script_t next = HB_SCRIPT_COMMON;
    for (size_t i = count; i > 0; --i)
    {
        if (weak_script(p.scripts[i - 1]))
        {
            p.scripts[i - 1] = next;
        }
        else
        {
            next = p.scripts[i - 1];
        }
    }

    /* Computation / Вычисление и обновление состояния. */
    p.bytes[count] = bytes[end];
    p.base = direction == FVM_TEXT_AUTO  ? FRIBIDI_PAR_ON
             : direction == FVM_TEXT_RTL ? FRIBIDI_PAR_RTL
                                         : FRIBIDI_PAR_LTR;
    if (!count)
    {
        if (direction == FVM_TEXT_AUTO)
        {
            p.base = FRIBIDI_PAR_LTR;
        }
        return FVM_OK;
    }
    fvm_detail::vector<FriBidiBracketType> brackets(count);


    /* Computation / Вычисление и обновление состояния. */
    fribidi_get_bidi_types(p.chars.begin(), (FriBidiStrIndex)count, p.types.begin());
    fribidi_get_bracket_types(p.chars.begin(), (FriBidiStrIndex)count, p.types.begin(), brackets.begin());
    if (!fribidi_get_par_embedding_levels_ex(
            p.types.begin(), brackets.begin(), (FriBidiStrIndex)count, &p.base, p.levels.begin()))
    {
        return FVM_OUT_OF_MEMORY;
    }
    return FVM_OK;
}
