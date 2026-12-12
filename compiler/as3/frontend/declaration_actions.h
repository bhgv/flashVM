/* Copyright (c) 2026 bhgv
 * EN: Declaration tree hooks called by the generated AS3 parser.
 * RU: Действия дерева деклараций, вызываемые сгенерированным парсером AS3.
 */
#ifndef AS3_DECLARATION_ACTIONS_H
#define AS3_DECLARATION_ACTIONS_H
#include "frontend.h"


/* EN: Open kind at the declaration's source offset. No operation during a syntax-only check.
 * RU: Открыть декларацию kind со смещением offset. При проверке синтаксиса действия нет. */
void as3_decl_open(As3DeclarationKind kind, long offset);


/* EN: Mark the name bounds on the most recent open declaration.
 * RU: Записать границы имени у последней открытой декларации. */
void as3_decl_name(long offset);
void as3_decl_name_end(long end);


/* EN: Close the most recent declaration after its final token, restoring its lexical parent.
 * RU: Закрыть последнюю декларацию после её конечного токена и восстановить родителя. */
void as3_decl_close(long end);
#endif
