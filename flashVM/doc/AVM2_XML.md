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
| `child(name)`, `children()`, `elements(name)`, `descendants(name)`, `attribute(name)`, `attributes()` | Produce an XMLList. Queries accept simple names and `"*"`. `child` also accepts `"@name"` and `"@*"` to select attributes. |
| `child(index)` | Accept a zero-based ordinal or its decimal string. Return the child at that position for each source node, with missing positions omitted. |
| `for...in`, `for each...in` | Enumerate zero-based numeric keys or node values in list order. A single XML node has one entry. |
| `list.(@id == "b")`, `list.(price > 2)` | Evaluate the predicate with the current XML node in scope. Keep matching nodes in source order. |
| `==`, `!=`, `===`, `!==` | Loose equality compares XML content and list entries in order. A singleton list can compare as its item, and an empty list equals `undefined`. Strict equality compares wrapper identity. |
| `contains(value)` | XML compares the structure of one XML candidate. XMLList uses loose equality to match any item to the candidate. |
| `length()`, `toString()`, `toXMLString()` | Return the item count, text for simple content, or serialized XML. |
| `hasSimpleContent()`, `hasComplexContent()` | An XML value is complex if it has an element child. An empty list is simple, a singleton follows its item, and a longer list is complex if any entry is an element. |
| `text()` | Return immediate text and CDATA children in an XMLList, in source order. On a list, combine the immediate text children of each item. |
| `copy()` | Clone XML or each item of an XMLList. The copied trees and attributes can change independently. |
| `parent()` | Read an element or text node's parent. For an XMLList, return the parent shared by every item. Roots, attribute snapshots and selections without a common parent return `undefined`. |
| `nodeKind()`, `childIndex()` | Read the kind or zero-based position of a node. Attributes and roots have position `-1`. A list of any size other than one raises TypeError #1086. |
| `<node id={s}>{value}</node>` | Escape attribute and text substitutions for their respective positions. An XML value contributes markup in element content. |

Assign a simple name with `x.@tag = value`. The runtime converts the value to
text and escapes it when serializing. `delete x.@tag` removes the named
attribute. `delete x.@*` removes ordinary attributes and preserves namespace
declarations. Updates accept an XML element or a one-item XMLList. Other
list lengths raise TypeError #1089 in the current update profile. Read an
attribute again to obtain its new value. Attribute selections are snapshots.

Trees and results belong to the VM heap. Parsing and serialization use the
shared 1 MiB XML limit. The ABC instruction `checkfilter` leaves an XML or
XMLList operand on the stack and raises TypeError #1123 for other values.
Structural equality compares element and attribute names by local name and
namespace URI, ignores attribute order and observes child order. Simple XML
content compares as text against a scalar. Qualified property lookup, namespace
retention on detached copies, child replacement, qualified predicates and the full XML
settings API remain open. [Equality](../src/avm2/xml_equal.cpp) · [Attribute updates](../src/avm2/xml_attributes.cpp) · [Tree methods](../src/avm2/xml_tree_methods.cpp) · [ABC test](../tests/avm2_xml.cpp)

[Runtime values](../src/avm2/xml_value.cpp) · [Selection](../src/avm2/xml_query.cpp) · [Enumeration](../src/avm2/enumeration.cpp) · [Flex fixture and run instructions](../tests/fixtures/avm2/README.md#xml-and-authored-media)

The `pushwith` instruction marks an object scope for dynamic lookup. Flex
uses it with `hasnext2` and `nextvalue` to visit XML nodes and append matching
nodes to a detached XMLList. A closure retains the scope and looks up the
current property when called. String scopes expose the implemented String members.
Default namespace instructions remain open. [Dynamic scope](../src/avm2/with_scope.cpp) · [Project](../tests/fixtures/avm2/demo/FilterProject.as)
