# Copyright (c) 2026 bhgv
"""Check that source language, provenance and project closure are explicit.
Проверить определение языка, происхождения и состава проекта."""
from pathlib import Path
import sys
from tempfile import TemporaryDirectory

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from help_editable_examples import EditableExamples, source_languages
from help_review_catalog import review_rows


# EN: Check commented AS3 package syntax and transitive legacy includes.
# RU: Проверить AS3 package с комментариями и вложенные включения AVM1.
def check():
    if source_languages(Path("examples/sample.as"), "package // comment\n{\n}") != ("as3",):
        raise ValueError("Commented AS3 document package misclassified")
    with TemporaryDirectory() as directory:
        root = Path(directory)
        (root / "nested").mkdir()
        (root / "entry.as2").write_text('#include "part.as"\ntrace(value);\n')
        (root / "part.as").write_text('#include "nested/value.as"\n')
        (root / "nested/value.as").write_text('var value = 5;\n')
        installed = {}
        registry = EditableExamples(lambda path, text, topic: installed.__setitem__(path, text), root)
        registry.add("trace(1);", "as2", "en")
        registry.linked("entry.as2", "en")
        rows = list(review_rows(registry, []))
        if {row[3] for row in rows} != {"inline-fragment", "linked-entry-review"}:
            raise ValueError("Inline snippet and linked project not distinguished")
        if len(registry.projects) != 1 or next(iter(registry.projects.values()))[1] != 3:
            raise ValueError("Nested includes missing from project")
    print("PASS help classification: commented AS3 package, provenance, nested includes")


if __name__ == "__main__":
    check()
