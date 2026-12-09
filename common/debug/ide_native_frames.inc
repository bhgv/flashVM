/* Copyright (c) 2026 bhgv
 * EN: Walk interrupted Linux stacks without calling the allocator or loader.
 * RU: Обходить прерванные стеки Linux без аллокатора и загрузчика.
 */

enum
{
    IDE_NATIVE_SCAN_WORDS = 256, /* Check stack words when optimized library code omits frame pointers. */
    IDE_NATIVE_FRAMES = 24,  /* Bound stack work and fit a sample in one pipe write. */
    IDE_NATIVE_MODULES = 192, /* Startup executable mappings available in handlers. */
    IDE_NATIVE_MODULE_PATH = 384, /* Maximum recorded absolute module path. */
    IDE_NATIVE_STACK_SPAN = 16 * 1024 * 1024 /* Maximum readable span above the interrupted SP. */
};


/* EN: One copied thread sample; pointers are machine addresses only.
 * RU: Один снимок потока. Указатели представлены только машинными адресами. */
typedef struct
{
    pid_t tid;                        /* OS thread identity. */
    unsigned count;                   /* Number of captured program counters. */
    unsigned confirmed;               /* Initial PCs from registers and the frame chain. */
    uintptr_t pc[IDE_NATIVE_FRAMES];   /* Interrupted PC followed by return addresses. */
} NativeSample;


/* EN: Executable mapping and ELF load bias copied before any VM threads start.
 * RU: Исполняемое отображение и смещение ELF, копируемые до запуска потоков VM. */
typedef struct
{
    uintptr_t start;                    /* First executable byte. */
    uintptr_t end;                      /* First byte after the executable range. */
    uint64_t identity;                 /* Installed file identity, or zero without a file. */
    uintptr_t bias;                     /* Runtime address minus ELF virtual address. */
    char path[IDE_NATIVE_MODULE_PATH];  /* Absolute ELF path when available. */
} NativeModule;

static NativeModule modules[IDE_NATIVE_MODULES]; /* Immutable after startup. */
static size_t module_count;                     /* Number of copied executable mappings. */
static char executable[IDE_NATIVE_MODULE_PATH]; /* Initial executable path from procfs. */
static int memory_fd = -1;                    /* Read-only /proc/self/mem for checked frame reads. */


/* EN: Copy executable extents from one loader entry; data is unused.
 * RU: Скопировать исполняемые диапазоны одного объекта. data не используется. */
static int copy_module(struct dl_phdr_info *info, size_t size, void *data)
{
    size_t i;
    struct stat status;
    const char *path = *info->dlpi_name ? info->dlpi_name : executable;
    const uint64_t identity = path[0] == '/' && !stat(path, &status) ? ide_native_identity(&status) : 0;
    (void)size;
    (void)data;
    for (i = 0; i < info->dlpi_phnum && module_count < IDE_NATIVE_MODULES; ++i)
    {
        const ElfW(Phdr) *segment = &info->dlpi_phdr[i];
        if (segment->p_type == PT_LOAD && (segment->p_flags & PF_X))
        {
            NativeModule *module = &modules[module_count++];
            module->start = info->dlpi_addr + segment->p_vaddr;
            module->end = module->start + segment->p_memsz;
            module->bias = info->dlpi_addr;
            module->identity = identity;
            snprintf(module->path, sizeof(module->path), "%s", path);
        }
    }
    return 0;
}


/* EN: Locate pc in the immutable mapping cache. Return NULL for JIT or later loads.
 * RU: Найти pc в неизменном списке отображений. Для JIT и поздней загрузки вернуть NULL. */
static const NativeModule *locate_module(uintptr_t pc)
{
    size_t i;
    for (i = 0; i < module_count; ++i)
    {
        if (pc >= modules[i].start && pc < modules[i].end)
        {
            return &modules[i];
        }
    }
    return NULL;
}


/* EN: Check whether an executable address follows a recognizable call.
 * Used only for scan candidates. pc is a candidate return address.
 * RU: Проверить, следует ли исполняемый адрес pc за распознаваемым вызовом.
 * Проверка нужна только для кандидатов, найденных сканированием. */
static int native_call_site(uintptr_t pc)
{
#if defined(__x86_64__)
    unsigned char bytes[5];
    if (pc >= sizeof(bytes) && locate_module(pc - 1) &&
        pread(memory_fd, bytes, sizeof(bytes), (off_t)(pc - sizeof(bytes))) == sizeof(bytes))
    {
        return bytes[0] == 0xe8 || (bytes[3] == 0xff && (bytes[4] & 0x38) == 0x10);
    }
#elif defined(__aarch64__)
    uint32_t instruction;
    if (pc >= sizeof(instruction) && !(pc & 3) && locate_module(pc - 1) &&
        pread(memory_fd, &instruction, sizeof(instruction), (off_t)(pc - sizeof(instruction))) == sizeof(instruction))
    {
        return (instruction & 0xfc000000U) == 0x94000000U ||
               (instruction & 0xfffffc1fU) == 0xd63f0000U;
    }
#endif
    return 0;
}


/* EN: Add bounded, labeled return-address candidates from the interrupted stack.
 * RU: Добавить явно помеченные кандидаты адресов возврата с прерванного стека. */
static void scan_stack(NativeSample *sample, uintptr_t stack)
{
    uintptr_t words[IDE_NATIVE_SCAN_WORDS];
    const ssize_t size = pread(memory_fd, words, sizeof(words), (off_t)stack);
    unsigned i;
    if (size <= 0)
    {
        return;
    }
    for (i = 0; i < (size_t)size / sizeof(words[0]) && sample->count < IDE_NATIVE_FRAMES; ++i)
    {
        unsigned duplicate = 0;
        if (!native_call_site(words[i]))
        {
            continue;
        }
        while (duplicate < sample->count && sample->pc[duplicate] != words[i] - 1)
        {
            ++duplicate;
        }
        if (duplicate == sample->count)
        {
            sample->pc[sample->count++] = words[i] - 1;
        }
    }
}


/* EN: Sample the interrupted context using a bounded frame-pointer chain.
 * Invalid/unreadable links stop the walk. No target pointers are dereferenced.
 * RU: Снять прерванный контекст по ограниченной цепочке указателей кадра.
 * Недоступная ссылка завершает обход. Адреса стека напрямую не разыменовываются. */
static void sample_thread(NativeSample *sample, const ucontext_t *context)
{
#if defined(__x86_64__)
    const uintptr_t stack = (uintptr_t)context->uc_mcontext.gregs[REG_RSP];
    uintptr_t frame = (uintptr_t)context->uc_mcontext.gregs[REG_RBP];
    const uintptr_t pc = (uintptr_t)context->uc_mcontext.gregs[REG_RIP];
#elif defined(__aarch64__)
    const uintptr_t stack = context->uc_mcontext.sp;
    uintptr_t frame = context->uc_mcontext.regs[29];
    const uintptr_t pc = context->uc_mcontext.pc;
#endif
    sample->tid = (pid_t)syscall(SYS_gettid);
    sample->count = 0;
    if (pc)
    {
        sample->pc[sample->count++] = pc;
    }
    while (sample->count < IDE_NATIVE_FRAMES && memory_fd >= 0 && frame >= stack &&
           frame - stack < IDE_NATIVE_STACK_SPAN && !(frame & (sizeof(uintptr_t) - 1)))
    {
        uintptr_t link[2];
        if (pread(memory_fd, link, sizeof(link), (off_t)frame) != sizeof(link) || !link[1])
        {
            break;
        }
        /* EN/RU: Map the call instruction, before the saved return PC / до адреса возврата. */
        sample->pc[sample->count++] = link[1] - 1;
        if (link[0] <= frame)
        {
            break;
        }
        frame = link[0];
    }
    sample->confirmed = sample->count;
    if (sample->count < 3 && memory_fd >= 0)
    {
        scan_stack(sample, stack);
    }
}
