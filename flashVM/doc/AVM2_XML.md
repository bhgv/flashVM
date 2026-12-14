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
| `child(name)`, `children()`, `elements(name)`, `descendants(name)`, `attribute(name)`, `attributes()` | Produce an XMLList. Queries accept simple names, QName values and `"*"`. `child` also accepts `"@name"` and `"@*"` to select attributes. |
| `x.ns::item`, `x.ns::[key]`, `x.@ns::id`, `x..ns::item` | Select using a Namespace and local name, with either operand supplied by ABC or the stack. Match the URI visible at each node, including prefixes rebound lower in the tree. |
| `x.*::item`, `x.@*::id` | Select a local name across any namespace. |
| `name()`, `localName()`, `namespace()`, `namespace(prefix)` | Read a node's QName, local spelling and resolved Namespace. An undeclared prefix returns undefined. |
| `child(index)` | Accept a zero-based ordinal or its decimal string. Return the child at that position for each source node, with missing positions omitted. |
| `for...in`, `for each...in` | Enumerate zero-based numeric keys or node values in list order. A single XML node has one entry. |
| `list.(@id == "b")`, `list.(price > 2)` | Evaluate the predicate with the current XML node in scope. Keep matching nodes in source order. |
| `==`, `!=`, `===`, `!==` | Loose equality compares XML content and list entries in order. A singleton list can compare as its item, and an empty list equals `undefined`. Strict equality compares wrapper identity. |
| `contains(value)` | XML compares the structure of one XML candidate. XMLList uses loose equality to match any item to the candidate. |
| `length()`, `toString()`, `toXMLString()` | Return the item count, text for simple content, or serialized XML. |
| `hasSimpleContent()`, `hasComplexContent()` | An XML value is complex if it has an element child. An empty list is simple, a singleton follows its item, and a longer list is complex if any entry is an element. |
| `text()` | Return immediate text and CDATA children in an XMLList, in source order. On a list, combine the immediate text children of each item. |
| `comments()`, `processingInstructions([name])` | Select immediate comments or instructions across XML or XMLList. The optional instruction name matches its target. |
| `namespaceDeclarations()`, `inScopeNamespaces()` | Return an Array of Namespace values. The first reports local declarations differing from inherited bindings. The second includes ancestors with nearest-prefix precedence. |
| `addNamespace(ns)`, `removeNamespace(ns)` | Add a declaration or remove unused declarations in the subtree while preserving expanded names. |
| `copy()` | Clone XML or each item of an XMLList. The copied trees and attributes can change independently. |
| `parent()` | Read a tree node's parent. For an XMLList, return the parent shared by every item. Roots, attribute snapshots and selections without a common parent return `undefined`. |
| `nodeKind()`, `childIndex()` | Read the kind or zero-based position of a node. Attributes and roots have position `-1`. A list of any size other than one raises TypeError #1086. |
| `<node id={s}>{value}</node>` | Escape attribute and text substitutions for their respective positions. An XML value contributes markup in element content. |

Assign an attribute with `x.@tag = value` or `x.@ns::[key] = value`.
The assigned value is converted to text. A new qualified attribute uses an
in-scope prefix or adds a local declaration. Deleting a named attribute
matches its URI and local name. Deleting `x.@*` preserves namespace
declarations. Read the attribute again to obtain its new value because
attribute selections are snapshots.

Named child assignment with text keeps the first matching node and
replaces its content. It removes duplicate matches and creates the named
element when there is no match. Assigning XML or XMLList inserts copies in
selection order at the first matching position. Inherited namespace
bindings on those replacements follow the copies. Deletion detaches the
selected children. These edits accept an XML element or one-item XMLList.
Other list lengths raise TypeError #1089 for named edits.

`default xml namespace = expr` affects unqualified element names, QName
construction and parsed XML within the current frame. The runtime captures
the setting when creating a function. Unqualified attributes use the empty
namespace. The verifier checks the method flag for `dxns` and `dxnslate`.

Trees and results belong to the VM heap. Parsing and serialization use the
shared 1 MiB XML limit. The ABC instruction `checkfilter` leaves an XML or
XMLList operand on the stack and raises TypeError #1123 for other values.
Structural equality compares element and attribute names by local name and
namespace URI, ignores attribute order and observes child order. Simple XML
content compares as text against a scalar.
[Equality](../src/avm2/xml_equal.cpp) · [Attribute edits](../src/avm2/xml_attributes.cpp) ·
[Child edits](../src/avm2/xml_edit.cpp) · [Namespace resolution](../src/avm2/xml_names.cpp) ·
[ABC test](../tests/avm2_xml.cpp)

[Runtime values](../src/avm2/xml_value.cpp) · [Selection](../src/avm2/xml_query.cpp) · [Enumeration](../src/avm2/enumeration.cpp) · [Flex fixture and run instructions](../tests/fixtures/avm2/README.md#xml-and-authored-media)

AS3 literals are accepted by the [Coco/R grammar](../../compiler/as3/frontend/README.md).
XML and XMLList calls given a string use the [VM tree parser](../src/standard/xml/xml_parse.cpp).
The same tree parser serves AVM1 XMLDocument with its own parse options.

## XML settings

Each AVM2 context owns five static XML properties.

| Property | Default | Effect |
| --- | --- | --- |
| `ignoreComments` | `true` | Skip comments when parsing. |
| `ignoreProcessingInstructions` | `true` | Skip processing instructions when parsing. |
| `ignoreWhitespace` | `true` | Skip whitespace-only nodes and trim ordinary text when parsing. |
| `prettyPrinting` | `true` | Insert structural line breaks and indentation when serializing XML. |
| `prettyIndent` | `2` | Spaces per level. Negative values render as zero spaces. |

`XML.settings()` returns an independent Object of the current values.
`XML.defaultSettings()` returns the defaults in the same form.
`XML.setSettings(snapshot)` applies Boolean or numeric fields of the proper
type. Missing and differently typed fields leave the current value in place.
Passing null, undefined or no argument resets all five settings. Parser
settings apply when constructing trees. Formatting changes apply to existing
trees. Flash separates serialized XMLList entries with line breaks in compact
mode as well. Comments and processing instructions retain their kind and content
across copies. Both kinds are skipped when the parent converts to simple text.
[Static settings](../src/avm2/xml_settings.cpp) ·
[XML serialization](../src/standard/xml/xml_output.cpp)

## Namespace editing and remaining coverage

Copying an attached element or serializing it separately preserves the nearest
ancestor bindings. `addNamespace` chooses an available prefix for a URI-only
argument. A conflicting prefix used by existing names keeps its current
binding. `removeNamespace` matches local declarations by URI and optional
prefix while retaining bindings used by an element or attribute name in their
scope. Remaining gaps include renaming methods, multi-item XMLList mutation
and exact prefix selection in every conflict case.
[Namespace methods](../src/avm2/xml_namespace_methods.cpp)

The `pushwith` instruction marks an object scope for dynamic lookup. Flex
uses it with `hasnext2` and `nextvalue` to visit XML nodes and append matching
nodes to a detached XMLList. A closure retains the scope and looks up the
current property when called. String scopes expose the implemented String members.
Qualified predicates may also resolve their names in the active XML scope. [Dynamic scope](../src/avm2/with_scope.cpp) · [Project](../tests/fixtures/avm2/demo/FilterProject.as)

[Qualified name fixture](../tests/fixtures/avm2/README.md#e4x-qualified-names-and-namespace-edits)
