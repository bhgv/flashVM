/* Copyright (c) 2026 bhgv
 * EN: File-format constants and read-only native ANE header checks. All
 * limits here describe file layouts, with no mapped image or host structures.
 * RU: Константы форматов и чтение заголовков нативного кода ANE. Все пределы
 * относятся к файлам, без загрузки образа и структур конкретного хоста.
 */
#ifndef FVM_ANE_BINARY_PRIVATE_H
#define FVM_ANE_BINARY_PRIVATE_H /* Internal declarations / Внутренние объявления. */
#include "flashvm/ane.h"

#define ANE_ELF_HEADER      64U          /* ELF64 header bytes / Длина заголовка ELF64. */
#define ANE_ELF_PROGRAM     56U          /* ELF64 program header bytes / Размер записи сегмента. */
#define ANE_ELF_SECTION     64U          /* ELF64 section header bytes / Размер записи секции. */
#define ANE_ELF_DYNAMIC     16U          /* ELF64 dynamic entry bytes / Размер динамической записи. */
#define ANE_ELF_CLASS64     2U           /* ELFCLASS64 / Класс ELF64. */
#define ANE_ELF_LITTLE      1U           /* ELFDATA2LSB / Младший байт первым. */
#define ANE_ELF_CURRENT     1U           /* EV_CURRENT / Версия формата. */
#define ANE_ELF_SYSV        0U           /* ELFOSABI_NONE / Базовый ABI. */
#define ANE_ELF_GNU         3U           /* ELFOSABI_GNU / ABI GNU. */
#define ANE_ELF_X64         62U          /* EM_X86_64 / x86-64. */
#define ANE_ELF_A64         183U         /* EM_AARCH64 / ARM64. */
#define ANE_ELF_DYN         3U           /* ET_DYN / Разделяемый объект. */
#define ANE_ELF_PT_LOAD     1U           /* File mapping / Загружаемый сегмент. */
#define ANE_ELF_PT_DYNAMIC  2U           /* Dynamic table / Динамическая таблица. */
#define ANE_ELF_PT_INTERP   3U           /* Program interpreter / Интерпретатор программы. */
#define ANE_ELF_EXECUTE     1U           /* PF_X / Исполняемые страницы. */
#define ANE_ELF_EXTENDED    0xffffU      /* Extended count/index / Расширенное число или индекс. */
#define ANE_ELF_DT_FLAGS_1  0x6ffffffbUL /* Loader flags / Флаги загрузчика. */
#define ANE_ELF_DF_1_PIE    0x08000000UL /* Position-independent executable / Программа PIE. */

#define ANE_PE_DOS          64U          /* DOS header through e_lfanew / До конца e_lfanew. */
#define ANE_PE_COFF         24U          /* Signature and file header / Сигнатура и заголовок. */
#define ANE_PE_MAX_SECTIONS 96U          /* Windows image section limit / Предел секций Windows. */
#define ANE_PE_SECTION      40U          /* Section header bytes / Длина записи секции. */
#define ANE_PE_DIRECTORY    8U           /* Data directory entry bytes / Длина записи каталога. */
#define ANE_PE_FIXED32      96U          /* Before PE32 directories / До каталогов PE32. */
#define ANE_PE_FIXED64      112U         /* Before PE32+ directories / До каталогов PE32+. */
#define ANE_PE_I386         0x014cU      /* IMAGE_FILE_MACHINE_I386 / x86. */
#define ANE_PE_X64          0x8664U      /* IMAGE_FILE_MACHINE_AMD64 / x86-64. */
#define ANE_PE_A64          0xaa64U      /* IMAGE_FILE_MACHINE_ARM64 / ARM64. */
#define ANE_PE_MAGIC32      0x010bU      /* PE32 optional header / Заголовок PE32. */
#define ANE_PE_MAGIC64      0x020bU      /* PE32+ optional header / Заголовок PE32+. */
#define ANE_PE_EXECUTABLE   0x0002U      /* Executable image / Исполняемый образ. */
#define ANE_PE_32BIT        0x0100U      /* 32-bit machine / 32-битная машина. */
#define ANE_PE_DLL          0x2000U      /* Dynamic library / Динамическая библиотека. */
#define ANE_PE_EXECUTE      0x20000000UL /* Section executable / Исполняемая секция. */
#define ANE_PE_MIN_ALIGN    512UL        /* Minimum file alignment / Минимальное выравнивание. */
#define ANE_PE_MAX_ALIGN    65536UL      /* Maximum file alignment / Максимальное выравнивание. */
#define ANE_PE_PAGE         4096UL       /* Low section alignment cutoff / Порог малых секций. */

#ifdef __cplusplus
extern "C" {
#endif


/* EN: Inspect size bytes borrowed from data for the exact counted platform.
 * No I/O, allocation, loading or retained references. FVM_OK means matching
 * header structure only. Reject incompatible formats with FVM_UNSUPPORTED,
 * malformed ranges with FVM_ERROR and missing arguments with FVM_INVALID_ARGUMENT.
 * RU: Проверить size заимствованных байтов data для точного имени platform.
 * Без ввода-вывода, аллокаций, загрузки или удержания ссылок. FVM_OK означает
 * совпадение структуры заголовков. Несовместимость даёт FVM_UNSUPPORTED,
 * порча границ — FVM_ERROR, отсутствие аргументов — FVM_INVALID_ARGUMENT. */
FVM_Result fvm_ane_check_binary(const void *data, size_t size, FVM_ANESpan platform);

#ifdef __cplusplus
}
#endif
#endif
