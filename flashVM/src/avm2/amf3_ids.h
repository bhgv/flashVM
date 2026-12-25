/* Copyright (c) 2026 bhgv
 * EN: Wire markers and bounds shared by the reader and writer of AS3 AMF.
 * RU: Коды формата и пределы для чтения и записи AMF из AS3.
 */
#ifndef FVM_AVM2_AMF3_IDS_H
#define FVM_AVM2_AMF3_IDS_H
#define FVM_AMF_ENCODING_0 0U /* AMF0 mode. */
#define FVM_AMF_ENCODING_3 3U /* AMF3 and the initial AS3 default. */
#define FVM_AVM2_AMF_ENCODING_ERROR 2008 /* Invalid objectEncoding enum value. */
#define FVM_AVM2_AMF_FORMAT_ERROR 2004 /* Unsupported or malformed serialized value. */
#define FVM_AMF3_VECTOR_INT 0x0dU /* Vector of signed 32-bit words. */
#define FVM_AMF3_VECTOR_UINT 0x0eU /* Vector of unsigned 32-bit words. */
#define FVM_AMF3_VECTOR_NUMBER 0x0fU /* Vector of IEEE-754 doubles. */
#define FVM_AMF3_VECTOR_OBJECT 0x10U /* Vector with a type name and nested AMF3 values. */
#define FVM_AMF3_VECTOR_VARIABLE 0U /* The decoded Vector permits length changes. */
#define FVM_AMF3_VECTOR_FIXED 1U /* The decoded Vector has fixed length. */
#define FVM_AMF3_DICTIONARY 0x11U /* Dictionary with object or String keys. */
#define FVM_AMF3_DICTIONARY_STRONG 0U /* Keep strong object keys. */
#define FVM_AMF3_DICTIONARY_WEAK 1U /* Observe object keys without keeping them alive. */
#define FVM_AMF3_U29_MAX 0x1fffffffUL /* Maximum U29 and bit mask for its encoded width. */
#define FVM_AMF3_INT_SIGN 0x10000000UL /* Sign bit of a U29 integer payload. */
#define FVM_AMF3_INT_MODULUS 0x20000000UL /* Modulus of the signed integer payload. */
#define FVM_AMF3_VAR_CONTINUES 0x80U /* More U29 bytes follow in its first three octets. */
#define FVM_AMF3_VAR_PAYLOAD 0x7fU /* Payload in each of the first three U29 octets. */
#define FVM_AMF3_VAR_WIDTH 7U /* Bits in each of the first three U29 octets. */
#define FVM_AMF3_VAR_SHORT_OCTETS 3U /* Octets before a full-width terminal octet. */
#define FVM_AMF3_LONG_THRESHOLD 0x200000UL /* First U29 requiring a fourth octet. */
#define FVM_AMF3_INLINE 1UL /* An odd reference header carries an inline value. */
#define FVM_AMF3_INLINE_TRAITS 2UL /* Inline object includes its trait descriptor. */
#define FVM_AMF3_EXTERNALIZABLE 4UL /* Trait supplies an externalizable payload. */
#define FVM_AMF3_DYNAMIC_TRAIT 8UL /* Named entries follow the sealed values. */
#define FVM_AMF3_TRAIT_INDEX_SHIFT 2U /* Bits before the trait reference index. */
#define FVM_AMF3_TRAIT_COUNT_SHIFT 4U /* Bits before the sealed member count. */
#define FVM_AMF3_REF_SHIFT 1U /* Bits before an object or String reference index or inline count. */
#define FVM_AMF3_REF_LIMIT (FVM_AMF3_U29_MAX >> FVM_AMF3_REF_SHIFT) /* Capacity of a reference field. */
#define FVM_AMF3_DEPTH_LIMIT 128U /* Maximum recursion for one value. */
#endif
