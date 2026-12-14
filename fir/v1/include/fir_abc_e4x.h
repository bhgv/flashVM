/* Copyright (c) 2026 bhgv
 * EN: Define FIR built-in member operands reserved for E4X lowering.
 * RU: Определить зарезервированные операнды FIR для понижения E4X.
 */
#ifndef FIR_ABC_E4X_H
#define FIR_ABC_E4X_H /* Shared source and backend E4X operand encodings. */

#define FIR_ABC_XML_ATTRIBUTE_OPERAND "@xml.attribute" /* Escape E4X attribute text. */
#define FIR_ABC_XML_CONTENT_OPERAND "@xml.content"     /* Escape E4X content text. */
#define FIR_ABC_XML_SELECT_OPERAND "@xml.select"      /* Followed by one digit of selector flags. */
#define FIR_ABC_XML_PUT_OPERAND "@xml.put"            /* Store a computed property through a namespace set. */
#define FIR_ABC_XML_DEFAULT_OPERAND "@xml.default"    /* Change the current method's XML default. */
#define FIR_ABC_XML_ATTRIBUTE 1U    /* Select attributes. / Выбрать атрибуты. */
#define FIR_ABC_XML_DESCENDANTS 2U  /* Select descendants. / Выбрать потомков. */
#define FIR_ABC_XML_QUALIFIED 4U    /* Use the evaluated namespace rather than open URIs. */
#define FIR_ABC_XML_FLAGS (FIR_ABC_XML_ATTRIBUTE | FIR_ABC_XML_DESCENDANTS | FIR_ABC_XML_QUALIFIED)

#endif
