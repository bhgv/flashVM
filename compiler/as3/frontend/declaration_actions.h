/* Copyright (c) 2026 bhgv
 * EN: Source tree hooks called by the generated AS3 parser.
 * RU: Действия дерева исходника, вызываемые сгенерированным парсером AS3.
 */
#ifndef AS3_DECLARATION_ACTIONS_H
#define AS3_DECLARATION_ACTIONS_H
#include "frontend.h"


/* EN: Open kind at the declaration's source offset. No operation during a syntax-only check.
 * RU: Открыть декларацию kind со смещением offset. При проверке синтаксиса действия нет. */
void as3_decl_open(As3DeclarationKind kind, long offset);


/* EN: Mark the inclusive name offset on the open declaration.
 * RU: Записать начальное смещение имени у открытой декларации. */
void as3_decl_name(long offset);


/* EN: End the declaration name at the exclusive offset end.
 * RU: Завершить имя декларации перед смещением end. */
void as3_decl_name_end(long end);


/* EN: Close the most recent declaration after its final token, restoring its lexical parent.
 * RU: Закрыть последнюю декларацию после её конечного токена и восстановить родителя. */
void as3_decl_close(long end);


/* EN: Open kind at offset in syntax collection mode.
 * RU: Открыть узел kind со смещением offset при сборе дерева синтаксиса. */
void as3_node_open(As3SyntaxKind kind, long offset);


/* EN: Put the preceding operand first under a new kind with the given operator span.
 * RU: Поместить предыдущий операнд первым в узел kind с диапазоном оператора. */
void as3_node_wrap(As3SyntaxKind kind, long offset, long length);


/* EN: Record the open node's token between offset and end.
 * RU: Записать токен открытого узла от offset до end. */
void as3_node_token(long offset, long end);


/* EN: Close the syntax node at end and restore its parent.
 * RU: Закрыть узел синтаксиса по смещению end и восстановить родителя. */
void as3_node_close(long end);
#endif
