/* Copyright (c) 2026 bhgv
 * EN: Carry the first FIR source diagnostic in caller-owned storage.
 * RU: Передавать первую диагностику исходника FIR в памяти вызывающего. */
#ifndef FIR_SOURCE_DIAGNOSTIC_H
#define FIR_SOURCE_DIAGNOSTIC_H

#include <stddef.h>

/* First source failure, copied into caller storage. Locations use original
     * UTF-8 bytes: zero-based offset/length, one-based physical line/byte column.
     * LF alone starts a line. No location means all location fields are zero. */
typedef enum
{
    FIR_DIAG_NONE = 0,
    FIR_DIAG_ARGUMENT,
    FIR_DIAG_INPUT,
    FIR_DIAG_ENCODING,
    FIR_DIAG_LIMIT,
    FIR_DIAG_RESOURCE,
    FIR_DIAG_SYNTAX,
    FIR_DIAG_SEMANTIC,
    FIR_DIAG_OUTPUT
} FirSourceDiagnosticKind;


typedef struct
{
    FirSourceDiagnosticKind kind;
    int code;         /* Coco/R syntax code; zero for other failures. */
    int has_location; /* A zero-length location is an insertion/EOF point. */
    size_t byte_offset;
    size_t byte_length;
    size_t line;
    size_t column;
} FirSourceDiagnostic;

#endif
