/* Copyright (c) 2026 bhgv
 * EN: Define FIR built-in member operands reserved for E4X lowering.
 * RU: Определить зарезервированные операнды FIR для понижения E4X.
 */
#ifndef FIR_ABC_E4X_H
#define FIR_ABC_E4X_H /* Shared source and backend E4X operand encodings. */

#define FIR_ABC_XML_ATTRIBUTE_OPERAND "@xml.attribute" /* Escape E4X attribute text. */
#define FIR_ABC_XML_CONTENT_OPERAND "@xml.content"     /* Escape E4X content text. */
#define FIR_ABC_XML_SELECT_OPERAND "@xml.select"      /* Followed by one hexadecimal flag digit. */
#define FIR_ABC_XML_PUT_OPERAND "@xml.put"            /* Store a computed property through a namespace set. */
#define FIR_ABC_XML_DELETE_OPERAND "@xml.delete"      /* Delete a computed property through a namespace set. */
#define FIR_ABC_XML_DEFAULT_OPERAND "@xml.default"    /* Change the current method's XML default. */
#define FIR_ABC_XML_ATTRIBUTE 1U    /* Select attributes. / Выбрать атрибуты. */
#define FIR_ABC_XML_DESCENDANTS 2U  /* Select descendants. / Выбрать потомков. */
#define FIR_ABC_XML_QUALIFIED 4U    /* Use the evaluated namespace rather than open URIs. */
#define FIR_ABC_XML_ANY_NAMESPACE 8U /* Select all namespaces, including the public one. */
#define FIR_ABC_XML_FLAG_DIGITS "0123456789abcdef" /* Hexadecimal text operand suffix. */


/* EN: Select the property operation supported by the native XML operands.
 * RU: Указать операцию свойства для нативных операндов XML. */
typedef enum
{
    FIR_ABC_XML_READ,   /* Read the matching nodes. / Прочитать найденные узлы. */
    FIR_ABC_XML_WRITE,  /* Set the selected property. / Записать выбранное свойство. */
    FIR_ABC_XML_DELETE  /* Remove the selected property. / Удалить выбранное свойство. */
} FirAbcXmlOperation;

#endif
