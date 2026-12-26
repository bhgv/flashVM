# Copyright (c) 2026 bhgv
"""Validated offline translations / Проверенные автономные переводы."""
import hashlib
import json
import re

LANGUAGE_HEADING = re.compile(
    r"^#{1,6}\s+(Русский|Russian|RU|English reference|English|Английский|EN)\s*#*\s*$",
    re.M | re.I)


# EN/RU: Distinguish authored bilingual sections from missing translations.
# Отличить авторские двуязычные разделы от отсутствующих переводов.
def bilingual_sections(body):
    matches = list(LANGUAGE_HEADING.finditer(body))
    languages = set("ru" if m[1].lower() in ("русский", "russian", "ru")
                    else "en" for m in matches)
    labels = re.findall(r"(?m)^\s*(?:\*\*)?(EN|RU)(?:\*\*)?:", body, re.I)
    return len(languages) == 2 or (bool(labels) and
        sum(label.lower() == "en" for label in labels) ==
        sum(label.lower() == "ru" for label in labels))


# EN/RU: Bind translated prose to the exact source revision.
# Привязать переведённый текст к точной редакции исходника.
def digest(body):
    return hashlib.sha256(body.encode("utf-8")).hexdigest()


# EN/RU: Load only completed translations; never silently use stale text.
# Загрузить только завершённые переводы; не использовать устаревшие тексты.
def translations(root):
    result = {}
    fragments = {}
    for path in sorted((root / "ide" / "localizations").glob("*.jsonl")):
        for line in path.read_text(encoding="utf-8").splitlines():
            item = json.loads(line)
            key = (item["source"], item["locale"], item["sha256"])
            if "part" in item:
                count, pieces = fragments.setdefault(key, (item["parts"], {}))
                if count != item["parts"] or item["part"] in pieces:
                    raise ValueError("duplicate localization fragment: " + str(key))
                pieces[item["part"]] = item["text"]
            else:
                if key in result:
                    raise ValueError("duplicate localization: " + str(key))
                result[key] = item["text"]
    for key, (count, pieces) in fragments.items():
        if key in result or set(pieces) != set(range(count)):
            raise ValueError("incomplete localization: " + str(key))
        result[key] = "".join(pieces[part] for part in range(count))
    return result


# EN/RU: Reject changes to fences, code, link destinations or structural table delimiters.
# Отклонить изменения ограждений, кода, адресов ссылок и разделителей таблиц.
def structurally_valid(source, translated):
    patterns = (
        r"(?ms)^\s*```[^\n]*\n.*?^\s*```",
        r"`[^`\n]+`",
        r"\]\(([^)\n]+)\)",
        r"(?m)^\s*\[([^\]\n]+)\]:\s*(\S+)",
    )
    if any(re.findall(pattern, source) != re.findall(pattern, translated)
           for pattern in patterns):
        return False
    counters = (r"!?\[[^\]\n]+\]\([^\n)]+\)", r"(?m)^#{1,6}\s", r"\|")
    if any(len(re.findall(pattern, source)) != len(re.findall(pattern, translated))
           for pattern in counters):
        return False
    return not re.search(r"(?:,\s*){5,}|(?:;\s*){5,}", translated)
