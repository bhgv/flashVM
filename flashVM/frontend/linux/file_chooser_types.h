/* Copyright (c) 2026 bhgv
 * EN: Shared host types, independent of the selected view.
 * RU: Общие типы хоста, независимые от выбранного представления.
 */
#ifndef FVM_FILE_CHOOSER_TYPES_H
#define FVM_FILE_CHOOSER_TYPES_H

#define FVM_FILE_CHOOSER_FILTERS 16U     /* Maximum supplied ActionScript filters. */
#define FVM_FILE_CHOOSER_LABEL 128U     /* Maximum UTF-8 bytes including terminator per label. */
#define FVM_FILE_CHOOSER_PATTERNS 512U  /* Maximum terminated pattern list per filter. */

/* EN: Keep the GSList layout for GTK. Release via the originating view.
 * RU: Сохранить размещение GSList для GTK. Освобождать через исходное представление. */
typedef struct FVM_FilePaths
{
    char *file;                   /* Owned by this list / Принадлежит списку. */
    struct FVM_FilePaths *next; /* Next path delivered by the chooser. */
} FVM_FilePaths;


/* EN: Retain a counted SWF file filter after returning from the owner callback.
 * RU: Сохранить фильтр SWF после возврата из обработчика владельца. */
typedef struct FVM_FileFilterSpec
{
    char label[FVM_FILE_CHOOSER_LABEL];       /* Caller-supplied label shown below the security title. */
    char patterns[FVM_FILE_CHOOSER_PATTERNS]; /* Semicolon-separated filename match patterns. */
} FVM_FileFilterSpec;
#endif
