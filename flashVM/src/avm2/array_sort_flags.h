/* Copyright (c) 2026 bhgv
 * EN: Public Array sort flags and their known option bits.
 * RU: Публичные флаги сортировки Array и их известные биты.
 */
#ifndef FVM_AVM2_ARRAY_SORT_FLAGS_H
#define FVM_AVM2_ARRAY_SORT_FLAGS_H

#define FVM_AVM2_ARRAY_CASE_INSENSITIVE 0x01UL /* Compare lowercase UTF-16 text. */
#define FVM_AVM2_ARRAY_DESCENDING 0x02UL       /* Reverse comparison direction. */
#define FVM_AVM2_ARRAY_UNIQUE_SORT 0x04UL      /* Return zero if two sort keys compare equal. */
#define FVM_AVM2_ARRAY_RETURN_INDICES 0x08UL   /* Return original indices without rewriting the receiver. */
#define FVM_AVM2_ARRAY_NUMERIC 0x10UL          /* Compare values converted to Number. */

#endif
