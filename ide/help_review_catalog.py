# Copyright (c) 2026 bhgv
"""Classify help sources by provenance, not by trace() alone.
Классифицировать исходники справки по происхождению, а не только trace()."""
import re

DOCUMENT = re.compile(r"\bclass\s+\w+\s+extends\s+(?:[\w.]+\.)?(?:Sprite|MovieClip)\b")
IMPLEMENT = re.compile(r"\bimplement\s+\w+\s*;")
INIT = re.compile(r"\binit\s*\(")
AVM1 = re.compile(r"\b(?:trace|attachMovie|createEmptyMovieClip)\s*\(")


# EN: Return a review category, not a claim of compilation or independence.
# RU: Вернуть категорию проверки, не утверждая успешность сборки или самостоятельность.
def classify(code, language, linked):
    if not linked:
        if (language == "as3" and DOCUMENT.search(code)) or (
                language == "limbo" and IMPLEMENT.search(code) and INIT.search(code)):
            return "inline-entry-review"
        return "inline-fragment"
    if language == "as3" and not DOCUMENT.search(code):
        return "linked-module-review"
    if language == "limbo" and not (IMPLEMENT.search(code) and INIT.search(code)):
        return "linked-module-review"
    if language in ("as1", "as2") and not AVM1.search(code):
        return "linked-module-review"
    return "linked-entry-review"


# EN: Return one review row for every installed draft and project, including its provenance.
# RU: Вернуть запись проверки каждого черновика и проекта с происхождением.
def review_rows(registry, runs):
    declared = {row[0] for row in runs}
    for key, name, language, category, origin in sorted(
            (key, *row) for key, row in registry.review.items()):
        yield key, name, language, "contract" if key in declared else category, origin
