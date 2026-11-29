/* Copyright (c) 2026 bhgv
 * EN: Own access policy shared by ordinary hybrid Tables and FVMG graph copies.
 * RU: Политика собственных слотов для гибридных Table и их копий FVMG.
 */
#ifndef FLASHVM_TABLE_ACCESS_HPP
#define FLASHVM_TABLE_ACCESS_HPP

#include "runtime.hpp"
#include "property_lookup.hpp"
#include <cstdio>

#define FVM_TABLE_CONST_NAME 0x10000U  /* Constant string-keyed own data. */
#define FVM_TABLE_CONST_INDEX 0x20000U /* Constant numeric own data at the decimal spelling. */
#define FVM_TABLE_READONLY 0x40000U    /* Fixed hybrid Table; stored under the empty attribute name. */
#define FVM_TABLE_ACCESS_FLAGS (FVM_TABLE_CONST_NAME | FVM_TABLE_CONST_INDEX | FVM_TABLE_READONLY)


/* EN: Test the container flag independently of its string and numeric slots.
 * RU: Проверить флаг контейнера независимо от строковых и числовых слотов. */
inline bool fvm_table_fixed(const FVM_Object &table)
{
    fvm_detail::map<fvm_detail::string, unsigned int>::const_iterator flags = table.attributes.find("");
    return flags != table.attributes.end() && (flags->second & FVM_TABLE_READONLY);
}


/* EN: Check a string-keyed assignment or deletion before any hook is called.
 * RU: Проверить запись или удаление по строковому ключу до вызова метаоперации. */
inline bool fvm_table_locked_name(FVM_Context *context, const FVM_Object &table,
    const fvm_detail::string &name)
{
    if (table.attributes.empty())
    {
        return false;
    }
    if (fvm_table_fixed(table))
    {
        return true;
    }
    if (table.resource_kind != FVM_RESOURCE_PLAIN_OBJECT)
    {
        return false;
    }
    fvm_detail::map<fvm_detail::string, unsigned int>::const_iterator flags =
        context ? fvm_property_find(context, table.attributes, name) : table.attributes.find(name);
    return flags != table.attributes.end() && (flags->second & FVM_TABLE_CONST_NAME);
}


/* EN: Keep a constant numeric key independent of an equally spelled string key.
 * RU: Хранить постоянный числовой ключ независимо от одноимённого строкового ключа. */
inline bool fvm_table_locked_index(const FVM_Object &table, unsigned long index)
{
    if (table.attributes.empty())
    {
        return false;
    }
    if (fvm_table_fixed(table))
    {
        return true;
    }
    if (table.resource_kind != FVM_RESOURCE_PLAIN_OBJECT)
    {
        return false;
    }
    char name[3*sizeof(unsigned long) + 1];
    std::sprintf(name, "%lu", index);
    fvm_detail::map<fvm_detail::string, unsigned int>::const_iterator flags = table.attributes.find(name);
    return flags != table.attributes.end() && (flags->second & FVM_TABLE_CONST_INDEX);
}

#endif
