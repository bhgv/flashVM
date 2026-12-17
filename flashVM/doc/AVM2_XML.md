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
| `parent()` | Read a tree node's parent, including the element owning an attached attribute. For an XMLList, return the parent shared by every item. Roots, detached attributes and selections without a common parent return `undefined`. |
| `nodeKind()`, `childIndex()` | Read the kind or zero-based position of a node. Attributes and roots have position `-1`. A list of any size other than one raises TypeError #1086. |
| `<node id={s}>{value}</node>` | Escape attribute and text substitutions for their respective positions. An XML value contributes markup in element content. |

Assign an attribute with `x.@tag = value` or `x.@ns::[key] = value`.
The assigned value is converted to text. XMLList entries convert individually
and join with one space between entries. A new qualified attribute uses an
in-scope prefix or adds a local declaration. Selections share the identity
and current value of each attached attribute. Deletion matches URI and local
name and detaches the wrapper, preserving its value. Deleting `x.@*` preserves
namespace declarations. [Live attribute identities](../src/avm2/xml_attribute_identity.cpp)

Named child assignment with text keeps the first matching node and
replaces its content. It removes duplicate matches and creates the named
element when there is no match. Assigning XML or XMLList inserts copies in
selection order at the first matching position. Inherited namespace
bindings on those replacements follow the copies. Deletion detaches the
selected children. Named deletion applies to each element in an XMLList,
including deletion of named attributes. Named assignment accepts an XML element
or a single-item XMLList. Assignment through a list with several items raises
TypeError #1089. An empty direct named child selection can resolve through
its source. The runtime first looks for a current match, then stages any
missing elements below a unique source. A missing child under several possible
parents raises TypeError #1089. A match can narrow a source with several
parents to one existing node. [Named deletion](../src/avm2/xml_delete.cpp) ·
[Selection origin](../src/avm2/xml_list_origin.cpp)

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

A `Multiname` or `MultinameL` selection matches the ABC namespaces and the
current XML default. An explicit QName selects its exact URI. Live selections
retain the set for later edits. Addition of two XML or XMLList values produces
a list with the original items in order. Inserting a whitespace-only string
preserves the text node. Serialization preserves spaces before the target of
a processing instruction. [Name sets](../src/avm2/xml_namespace_sets.cpp) ·
[Regression](../tests/fixtures/avm2/demo/E4XNamespaceSetMovie.as)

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

## Tree edits

| Operation | Behavior |
| --- | --- |
| `appendChild`, `prependChild`, `insertChildBefore`, `insertChildAfter` | Insert XML or XMLList entries in order. With a null anchor, before appends and after prepends. A foreign anchor returns undefined. |
| `replace(indexOrName, value)`, `setChildren(value)` | Replace a child at an index or replace matches at the first matching position. A missing name leaves the tree intact. `setChildren` replaces the entire child sequence. String inputs follow the corresponding SWF 9 markup or text conversion. |
| `setLocalName`, `setName`, `setNamespace` | Rename an element or attribute in place. The first two also change a processing instruction's target. Invalid names raise TypeError #1117. An attached attribute uses an available prefix for a qualified name. A collision on its expanded name detaches the displaced attribute. |
| `list[index] = value`, `delete list[index]` | Edit existing XMLList items and their live parent tree. A detached list or an editable child selection can append. An indexed write through an empty named attribute selection creates it if it is still missing. Deletion compacts the indices. |
| `normalize()` | Merge adjacent text and CDATA in element content and XMLList order, retaining the first node and detaching consumed nodes. Drop whitespace-only runs inside elements and empty runs in XMLList order. Return the original XML or XMLList. |
| `hasOwnProperty(name)`, `propertyIsEnumerable(index)`, `valueOf()` | Check named membership, check a numeric position for enumeration or return the original identity. |

Insertion preserves an unparented XML wrapper when its name bindings fit the
destination. Inserting a parented node keeps an independent copy. Cycles
raise TypeError #1118 before any child or parent edges are published.

On `XMLList`, the selector methods concatenate results in list order.
Methods such as `appendChild`, `setName` and `namespace()` operate on a
single XML item. An empty list or a list with several items raises
`TypeError #1086` for those methods. `copy()` provides independent copies
of the list's items. The static `XML.length` and `XMLList.length` constants
give the constructor arity, one. The instance `length()` method returns the
item count.
[XMLList fixture](../tests/fixtures/avm2/demo/E4XListMembersMovie.as)

[Child order](../src/avm2/xml_child_methods.cpp) ·
[Renaming](../src/avm2/xml_rename.cpp) ·
[XMLList indices](../src/avm2/xml_list_edit.cpp) ·
[Selection origin](../src/avm2/xml_list_origin.cpp) ·
[Normalization](../src/avm2/xml_normalize.cpp)

### Mutation notifications

`XML.setNotification(callback)` registers a callback on one XML identity.
`notification()` returns it, and `setNotification(null)` removes it. Copies
start without an observer. The callback receives the current observer node, the
command, the target, a value and a command-specific detail. It runs after the
edit is published, first at the target and then at its current ancestors.
Child edits, named attributes, simple text changes and renames are covered.
Namespace declaration changes, normalization and some XMLList edit paths still
need notifications. [Dispatch](../src/avm2/xml_notification.cpp) ·
[Fixture](../tests/fixtures/avm2/demo/E4XTreeEditMovie.as)

## Namespace editing and remaining coverage

Rebinding a prefix updates the visible declarations returned by
`namespace(prefix)`, `namespaceDeclarations()` and `inScopeNamespaces()`.
Existing names keep their URIs. The writer selects a prefix for output by
URI while the tree keeps its declarations. `in` checks a child or attribute
name or a numeric XML or XMLList index without building a selection.


Copying an attached element or serializing it separately preserves the nearest
ancestor bindings. `addNamespace` installs an explicit prefix, including a
replacement for a prefix already in use. Existing names retain their URI and
local spelling. The runtime can choose a fresh serialization prefix for names
on the changed element and retain the former lexical binding in dependent
child branches. A Namespace whose prefix is undefined supplies no declaration.
`removeNamespace` keeps declarations used by a name in their scope.
Flash's generated-prefix spelling and exact namespace list order remain open.
[Binding implementation](../src/avm2/xml_namespace_rebind.cpp)

A QName from an attribute's `name()` retains its attribute flag when reused
as a computed key. Child selections, `elements()`, `text()`, `comments()` and
`processingInstructions()` can insert into their original tree. With several
source elements, an append can use the live parent of the last selected node
when that parent still belongs to the source. Existing entries in descendant
and numeric `child()` selections support indexed edits.
An unresolved origin on a descendant or numeric child still limits appends.
Selections which contain both an element and its text descendants normalize
the top-level text runs before normalizing the selected element.
[Namespace methods](../src/avm2/xml_namespace_methods.cpp)

The `pushwith` instruction marks an object scope for dynamic lookup. Flex
uses it with `hasnext2` and `nextvalue` to visit XML nodes and append matching
nodes to a detached XMLList. A closure retains the scope and looks up the
current property when called. String scopes expose the implemented String members.
Qualified predicates resolve their names in the active XML scope. Runtime
namespace names can also find a matching trait in an authored class scope.
Simple XML and a singleton XMLList forward a missing callable name to String
when no child shadows it. A property read still produces an XML selection.
[Dynamic scope](../src/avm2/with_scope.cpp) · [Runtime names](../src/avm2/qualified_names.cpp) ·
[Project](../tests/fixtures/avm2/demo/FilterProject.as)

[Qualified name fixture](../tests/fixtures/avm2/README.md#e4x-qualified-names-and-namespace-edits)
