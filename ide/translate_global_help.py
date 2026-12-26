# Copyright (c) 2026 bhgv
"""Optional local Argos/CT2 translation maintenance; never required by deployed IDE.
Необязательное локальное обновление переводов Argos/CT2; не требуется при запуске IDE.
"""
import argparse
import json
from pathlib import Path
import re
from build_global_help import ROOT, inventory
from global_help_locales import bilingual_sections, digest, structurally_valid, translations

PROTECTED = re.compile(
    r"(`+[^`\n]+`+|!?\[[^\]\n]+\]\([^\n)]*\)|"
    r"\[[^\]\n]+\]:\s*\S+|https?://[^\s)>]+|<[^>\n]+>|"
    r"[|*\[\]]+|\b\w+(?:[._/:-]\w+)+\b|\b[A-Z][A-Z0-9_]{2,}\b)")


# EN/RU: Keep fences and syntax intact; send only prose spans to the local model.
# Сохранить ограждения и синтаксис; передавать локальной модели только текст.
def segments(body, source):
    fence = None
    for line in body.splitlines(keepends=True):
        marker = re.match(r"^\s*(```|~~~)", line)
        if marker:
            fence = None if fence == marker[1] else marker[1]
            yield False, line
            continue
        if fence or line.startswith(("    ", "\t")) or not line.strip():
            yield False, line
            continue
        prefix = re.match(r"^(\s*(?:#{1,6}\s+|[-+>]\s+|\d+\.\s+)?)(.*?)(\s*)$", line, re.S)
        yield False, prefix[1]
        for index, part in enumerate(PROTECTED.split(prefix[2])):
            if not part:
                continue
            if index % 2:
                yield False, part
                continue
            for sentence in re.findall(r".{1,380}(?:\s|$)|.{1,380}", part):
                letters = re.findall(r"[А-Яа-яЁё]" if source == "ru" else r"[A-Za-z]", sentence)
                yield len(letters) > 2, sentence
        yield False, prefix[3]


# EN/RU: Translate and validate a revision; do not overwrite authored or existing approved text.
# Перевести и проверить редакцию, не перезаписывая авторский или принятый текст.
def run(args):
    import ctranslate2
    import sentencepiece
    sp = sentencepiece.SentencePieceProcessor(model_file=str(args.model / "sentencepiece.model"))
    translator = ctranslate2.Translator(str(args.model / "model"), device="cpu",
                                        compute_type="int8", intra_threads=args.threads)
    target = "ru" if args.source == "en" else "en"
    existing = translations(ROOT)
    pairs, _ = inventory(ROOT)
    cache = {}
    tasks = []
    for key, pair in pairs.items():
        if len(pair) != 1 or args.source not in pair:
            continue
        relative, body = pair[args.source]
        if bilingual_sections(body) or (relative, target, digest(body)) in existing:
            continue
        if args.prefix and not relative.startswith(args.prefix):
            continue
        tasks.append((relative, body))
    tasks.sort(key=lambda item: len(item[1]))
    with args.output.open("a", encoding="utf-8") as destination:
        for relative, body in tasks:
            sequence = list(segments(body, args.source))
            keys = sorted({part.strip() for needed, part in sequence
                           if needed and part.strip() and part.strip() not in cache})
            for offset in range(0, len(keys), 128):
                batch = keys[offset:offset + 128]
                tokens = [sp.encode(part, out_type=str) for part in batch]
                results = translator.translate_batch(tokens, beam_size=1,
                    max_batch_size=2048, batch_type="tokens", max_decoding_length=256)
                for part, result in zip(batch, results):
                    cache[part] = sp.decode(result.hypotheses[0])
            result = []
            for needed, part in sequence:
                if needed and part.strip():
                    left = part[:len(part) - len(part.lstrip())]
                    right = part[len(part.rstrip()):]
                    result.append(left + cache[part.strip()] + right)
                else:
                    result.append(part)
            translated = "".join(result)
            if structurally_valid(body, translated):
                destination.write(json.dumps({"source": relative, "locale": target,
                    "sha256": digest(body), "text": translated}, ensure_ascii=False) + "\n")
                destination.flush()
                print("Translated / Переведено:", relative, flush=True)
            else:
                print("Rejected / Отклонено:", relative, flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", choices=("en", "ru"), required=True)
    parser.add_argument("--model", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--prefix", default="")
    parser.add_argument("--threads", type=int, default=3)
    run(parser.parse_args())
