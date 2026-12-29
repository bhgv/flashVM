/* Copyright (c) 2026 bhgv
 * EN: Shared capacity for runtime and decoded AS3 dictionaries.
 * RU: Общий предел ёмкости словарей AS3 при выполнении и чтении.
 */
#ifndef FVM_AVM2_DICTIONARY_IDS_H
#define FVM_AVM2_DICTIONARY_IDS_H
#define FVM_AVM2_DICTIONARY_ENTRY_LIMIT 65536U /* Maximum published pairs in one Dictionary. */
#define FVM_DICTIONARY_INITIAL_BUCKETS 8U /* Initial power of two, grown with the slot range. */
#define FVM_DICTIONARY_HASH_START 2166136261U /* FNV-1a initial state for counted bytes. */
#define FVM_DICTIONARY_HASH_FACTOR 16777619U /* FNV-1a multiplier. */
#define FVM_DICTIONARY_HASH_MIX 0x85ebca6bU /* Spread binary64 high bits across bucket bits. */
#endif
