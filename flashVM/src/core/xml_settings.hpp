/* Copyright (c) 2026 bhgv
 * EN: Own the E4X parser and serializer settings for a VM context.
 * RU: Хранить настройки разбора и записи E4X в контексте VM.
 */
#ifndef FVM_CORE_XML_SETTINGS_HPP
#define FVM_CORE_XML_SETTINGS_HPP

#define FVM_E4X_DEFAULT_INDENT 2 /* Default number of spaces per XML level. */


/* EN: Primitive owner-local settings, copied by value when an operation begins.
 * RU: Простые настройки контекста, копируемые при начале операции. */
struct FVM_XmlSettings
{
    bool ignore_comments;     /* Skip comment tokens when parsing E4X. */
    bool ignore_instructions; /* Skip processing instructions when parsing E4X. */
    bool ignore_whitespace;   /* Trim XML whitespace when parsing E4X text. */
    bool pretty_printing;     /* Indent markup when performing an E4X conversion. */
    int pretty_indent;        /* Requested signed indentation in spaces. */


    /* EN: Initialize the five Player 9 defaults. / RU: Установить пять настроек Player 9. */
    FVM_XmlSettings() : ignore_comments(true), ignore_instructions(true), ignore_whitespace(true),
        pretty_printing(true), pretty_indent(FVM_E4X_DEFAULT_INDENT)
    {
    }
};
#endif
