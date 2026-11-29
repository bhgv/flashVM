# Portable Table access attributes

[Русский](table_access.ru.md) · [C declarations](../include/styxrpc/named_cell.h) · [Shared value frames](named_cell.md)

FVMG schemas 8 and 9 carry Table access information in the existing object attribute records. This applies to hybrid Table nodes of kind zero. Each record carries one counted key and one big-endian UInt32 mask.

| Mask | Attribute key | Effect |
| --- | --- | --- |
| `0x10000` | Exact own String key | Const named slot. |
| `0x20000` | Canonical decimal spelling of an existing own index | Const indexed slot. |
| `0x40000` | Empty name | Fixed shape and readonly own slots. |

One attribute record combines the bits for a shared spelling. A string and numeric key remain separate. The empty name can have both the whole-Table bit and its own named-slot bit. Keep the low 16 bits reserved for existing AVM1 attributes. An ordinary Table with no access bits retains the existing encoding and defaults to mutable. An attachment cannot occupy a protected slot. The receiver checks each key against the decoded graph before making the object available.

The C SDK treats FVMG as an opaque checked envelope. It relays the original bytes, including these attributes, through named, cell and typed byte carriers. Access checks occur in the FlashVM and DisVM graph consumers. Replacing an entire value in a writable cell remains a separate operation.

[C preservation fixture](../tests/named_cell.c) · [Structured frames](named_structured_read.md)
