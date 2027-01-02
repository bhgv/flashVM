/* Copyright (c) 2027 bhgv
 * EN: Stateless Unicode basename wildcard matching on private byte snapshots.
 * RU: Сопоставление Unicode-имени с маской по частным снимкам байтов.
 */


/* EN: Decode strict UTF-8 into caller-owned scalar storage. Fold the same
 * ASCII and Russian letters as the Limbo matcher. Return -1 on invalid bytes.
 * RU: Декодировать строгий UTF-8 в буфер вызывающего и привести регистр
 * ASCII и русских букв, как в Limbo. При неверных байтах вернуть -1. */
static int name_runes(const uchar *src, int count, unsigned int *out)
{
    int used = 0;
    for (int i = 0; i < count;)
    {
        int c = dvm_pattern_scalar(src, count, &i);
        if (c < 0)
        {
            return -1;
        }
        out[used++] = dvm_pattern_fold((uint32_t)c);
    }
    return used;
}


/* EN: Consume one literal, question mark or bracket class in pattern.
 * Return next scalar index or -1. An unclosed class is a literal '['.
 * RU: Прочитать литерал, вопрос или класс в pattern. Вернуть следующий
 * индекс или -1. Незакрытый класс — литерал '['. */
static int name_atom(const unsigned int *pattern, int count, int i, unsigned int c)
{
    if (i >= count)
    {
        return -1;
    }
    if (pattern[i] == '[')
    {
        int k = i+1;
        const int negative = k < count && (pattern[k] == '!' || pattern[k] == '^');
        int match = 0;
        k += negative;
        while (k < count && pattern[k] != ']')
        {
            const unsigned int low = pattern[k++];
            unsigned int high = low;
            if (k+1 < count && pattern[k] == '-' && pattern[k+1] != ']')
            {
                high = pattern[k+1];
                k += 2;
            }
            if (low <= c && c <= high)
            {
                match = 1;
            }
        }
        if (k < count)
        {
            return match != negative ? k+1 : -1;
        }
    }
    return pattern[i] == '?' || pattern[i] == c ? i+1 : -1;
}


/* EN: Whole-name match using one remembered star. Inputs are scalar arrays
 * with their lengths; no managed addresses or recursive backtracking.
 * RU: Сопоставить имя целиком с одной запомненной звёздочкой. Входы —
 * массивы символов и длины; без ссылок на кучу и рекурсивного перебора. */
static int name_match(const unsigned int *pattern, int count, const unsigned int *name, int size)
{
    int i = 0, j = 0, star = -1, saved = 0;
    while (j < size)
    {
        if (i < count && pattern[i] == '*')
        {
            star = i++;
            saved = j;
            continue;
        }
        const int next = name_atom(pattern,count,i,name[j]);
        if (next >= 0)
        {
            i = next;
            ++j;
        }
        else if (star >= 0)
        {
            i = star+1;
            j = ++saved;
        }
        else
        {
            return 0;
        }
    }
    while (i < count && pattern[i] == '*')
    {
        ++i;
    }
    return i == count;
}


/* [GC:] EN: Capture the call's two byte slices and compare on private
 * storage. Return -1 for an unsupported extent so Limbo can match it.
 * RU: Скопировать два байтовых среза кадра и сопоставить в частной
 * памяти. При неподдерживаемой длине вернуть -1 для разбора Limbo. */
void Filebytes_matchName(void *frame)
{
    F_Filebytes_matchName call;
    dvm_sys_capture(frame,&call,sizeof(call),offsetof(F_Filebytes_matchName,ret),sizeof(*call.ret));
    const int plen = byte_count(call.pattern,Filebytes_Block);
    const int nlen = byte_count(call.name,Filebytes_Block);
    WORD result = -1;
    uchar pbytes[Filebytes_Block], nbytes[Filebytes_Block];
    unsigned int pattern[Filebytes_Block], name[Filebytes_Block];
    if (plen >= 0 && nlen >= 0 &&
        (!plen || !dvm_runtime_bytes_snapshot(call.pattern->data,pbytes,plen)) &&
        (!nlen || !dvm_runtime_bytes_snapshot(call.name->data,nbytes,nlen)))
    {
        const int pc = name_runes(pbytes,plen,pattern);
        const int nc = name_runes(nbytes,nlen,name);
        if (pc >= 0 && nc >= 0)
        {
            result = name_match(pattern,pc,name,nc);
        }
    }
    dvm_sys_scalar_result(&result,call.ret,sizeof(result));
}
