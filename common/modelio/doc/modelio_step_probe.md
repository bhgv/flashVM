# modelio_step_probe

[Русский](modelio_step_probe.ru.md) · [ModelIO](../README.md) · [Header](../include/modelio/step.h)

```c
modelio_step_status modelio_step_probe(const void *data, size_t size,
    const modelio_step_limits *limits, modelio_step_info *out);
```

Link `modelio` (C99 implementation, C89-callable ABI); no C++ or STEPcode.
Inspect printable ASCII Part 21 including escaped STEP strings, comments,
standard FILE_DESCRIPTION/FILE_NAME/FILE_SCHEMA header sequence, one `DATA;`
section, simple/complex entity records and end marker. The schema string must
exactly identify one pinned AP203, AP203e2, AP214 or AP242 schema. Other schema
identifiers (including suffixes/multiple schemas) or unsupported syntax are
not admitted. This is structural inspection, not EXPRESS type checking.

- `data`, `size`: borrowed stable accessible byte extent (not NUL terminated).
- `limits`: required, `max_input_bytes` caps size; `max_instances` caps DATA
  records; `max_entity_id` in 1..16777215 bounds #IDs and two bitmaps;
  `max_depth` in 1..64 caps nesting; `max_token_bytes` positive caps each
  lexical token/comment (name/numeral/enum also capped at 255 bytes).
  `max_output_bytes` is ignored in this operation.
- `out`: required writable struct, filled only on success with profile,
  number of unique instances and largest defined ID (0 for empty DATA).

`MODELIO_STEP_OK` or `ARGUMENT` (bad pointers/limit ranges), `MALFORMED`
(inconsistent grammar, duplicate/missing ID), `LIMIT`, `MEMORY`,
`UNSUPPORTED` (schema/lexical feature). No filesystem, global state, model
allocation or retained input. Synchronous, thread-safe with distinct outputs
and immutable inputs. Not proof of a safe native decode. See the [C test](../tests/step_test.c)
and [transcode](modelio_step_transcode.md).
