# XML and XMLList in SWF 9

[Русский](AVM2_XML.ru.md) · [AVM2 roadmap](AVM2_ROADMAP.md)

The AVM2 runtime reads E4X trees through native, bounded XML storage. XML
represents one node. XMLList is an ordered selection. Repeating an element
lookup shares the node wrapper within the movie's execution context.

| Expression or method | Result |
| --- | --- |
| `new XML(text)`, `new XMLList(text)` | Parse a single root or an ordered sequence. An incomplete element raises `TypeError` with error ID 1090. `new XML(xml)` copies the tree and `XML(xml)` returns the same value. |
| `x.item`, `x.*`, `list[0]` | Select children by name or wildcard. Indices are zero-based and an absent index returns `undefined`. |
| `x.@id`, `x.@*`, `x..item`, `x..@id` | Select attributes or search descendants. |
| `child(name)`, `children()`, `elements(name)`, `descendants(name)`, `attribute(name)`, `attributes()` | Produce an XMLList. Supported query arguments are simple names and `"*"`. |
| `length()`, `toString()`, `toXMLString()` | Return the item count, text for simple content, or serialized XML. |
| `<node id={s}>{value}</node>` | Escape attribute and text substitutions for their respective positions. An XML value contributes markup in element content. |

Trees and results belong to the VM heap. Parsing and serialization use the
shared 1 MiB XML limit. This profile covers reads. Mutation, namespace
resolution, E4X filters and the full XML settings API remain open.

[Runtime values](../src/avm2/xml_value.cpp) · [Selection](../src/avm2/xml_query.cpp) · [Flex fixture and run instructions](../tests/fixtures/avm2/README.md#xml-and-authored-media)
