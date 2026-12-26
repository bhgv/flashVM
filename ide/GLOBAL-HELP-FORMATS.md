# Global help: formats, translations and AS2 search

[Русский](GLOBAL-HELP-FORMATS.ru.md) · [IDE](README.md) · [Workspace](../README.md)

## Reading and searching

- The localized global table of contents includes Markdown/RST, HTML documentation,
  plain text manuals and licenses, documentation CSV/JSONL inventories, man source,
  PDF text projections and recoverable CHM topics.
- Original sources are retained. Binary projections are bound to SHA-256 and the
  original repository path; a changed original requires a refreshed projection.
  PDF rendering is textual, not a facsimile of typography/figures. The existing
  DotZLib CHM has damaged compressed blocks; the projection lists recovered and
  unavailable topics rather than misrepresenting the book as complete.
- AS2 live suggestions use the compact index. Submit Find to scan the entire
  installed language's full-text shards, including body paragraphs beyond excerpts.
  Search returns up to 80 results and opens exact installed paths across profiles.
  The AS3 reader continues to use its full-text index.
- Machine translations are revision-bound drafts. Markdown structure is checked;
  semantics/terminology still require human review. The language switch links to
  the source counterpart; missing translations remain visibly marked.

## Maintenance

The optional host tool `translate_global_help.py` accepts a local Argos/CT2
model directory containing `model/` and `sentencepiece.model`. Install Python
`ctranslate2` and `sentencepiece` on the maintenance machine, not in the IDE.
For example:

```sh
python ide/translate_global_help.py --source en --model /path/to/translate-en_ru \
  --output /tmp/ru-draft.jsonl
```

Review candidate lines, merge unique source/locale/SHA-256 records into
`ide/localizations/*.jsonl`, and rebuild the help volumes. An outdated hash is
never accepted. A source may intentionally have both language sections in one
file. The coverage test reports authored, machine and missing translations;
`--require-translations` fails if any language views still use a fallback.

See [source format adapter](global_help_formats.py), [localization loader](global_help_locales.py)
and [coverage test](tests/check_global_help.py).

[Editable examples for all four languages](examples/help-workflow/README.md).
