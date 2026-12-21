# Copyright (c) 2026 bhgv
"""Generate compact Limbo scanner tables and a value-only token cursor.
Сгенерировать компактные таблицы сканера Limbo и курсор по токенам.
"""

import argparse
import os
from pathlib import Path
import re
import subprocess
import tempfile

# This appended facade uses only generated scanner tables and byte coordinates.
# Trivia includes whitespace and skipped comments; no second recognizer is used.
FACADE = r"""
previousend: int; # End of the last returned generated token, in bytes.
pending: int; # One token held while preceding trivia is returned.
pendingkind, pendingfirst, pendinglast: int; # Saved generated token values.


initialized: int; # Generated read-only tables are built once per private module instance.


# Start at a verified normal-state token boundary; return zero on invalid byte offset.
# The caller must establish lexical safety, not just UTF-8 alignment. Tables/recognition
# remain generated. No partial string/comment continuation state is inferred here.
resetat(data: array of byte, first: int): int
{
    if (first < 0 || first > len data ||
        (first < len data && (int data[first] & 16rc0) == 16r80)) {
        return 0;
    }
    input = data;
    scanpos = first;
    scanline = scancol = 1;
    Errors = Sym = 0;
    S_Pos = S_Len = S_NextPos = S_NextLen = 0;
    previousend = first;
    pending = 0;
    if (!initialized) {
        tables();
        initialized = 1;
    }
    return 1;
}


# Borrow immutable input and reset to its beginning; no UI or channel operation.
# The caller owns the bytes until the next reset; the scanner does not mutate them.
reset(data: array of byte)
{
    resetat(data, 0);
}


# Return (class, first, last) with half-open UTF-8 byte offsets.
# Classes: -1 EOF, 0 punctuation, 1 name, 2 number, 3 literal, 4 keyword, 5 trivia.
# Input and all table storage stay in this Dis process; no native pointers escape.
next(): (int, int, int)
{
    if (pending) {
        pending = 0;
        previousend = pendinglast;
        return (pendingkind, pendingfirst, pendinglast);
    }
    token := S_Get();
    kind := 0;
    if (token == EOF_Sym) {
        kind = -1;
    } else if (token == identSym) {
        kind = 1;
    } else if (token == numberSym) {
        kind = 2;
    } else if (token == quotedSym || token == runeSym) {
        kind = 3;
    } else if (token != No_Sym) {
        kind = 4;
    }
    first := S_NextPos;
    last := first + S_NextLen;
    if (first > previousend) {
        pending = 1;
        pendingkind = kind;
        pendingfirst = first;
        pendinglast = last;
        start := previousend;
        previousend = first;
        return (5, start, first);
    }
    previousend = last;
    return (kind, first, last);
}
"""


# EN: Remove epsilon steps from the states reachable after one byte.
# RU: Учесть переходы без чтения байта для достигнутых состояний.
def closure(states, epsilon):
    seen = set(states)
    remaining = list(seen)
    while remaining:
        for target in epsilon[remaining.pop()]:
            if target not in seen:
                seen.add(target)
                remaining.append(target)
    return frozenset(seen)


# EN: Emit compact byte classes, transition rows and longest-match token priorities.
# RU: Создать классы байтов, таблицу переходов и приоритеты токенов для длиннейшего совпадения.
def deterministic_tables(edges, finals):
    epsilon = [[] for _ in finals]
    transitions = [[] for _ in range(256)]
    for source, target, low, high, _ in edges:
        if low == -1:
            epsilon[source].append(target)
        else:
            for byte in range(low, high + 1):
                transitions[byte].append((source, target))

    classes = {}
    byte_classes = [classes.setdefault(tuple(row), len(classes)) for row in transitions]
    states = [closure([0], epsilon)]
    indexes = {states[0]: 0}
    accepting = []
    table = []
    for stateset in states:
        accepting.append(min((finals[state] for state in stateset if finals[state] > 0), default=0))
        for row in classes:
            targets = closure((target for source, target in row if source in stateset), epsilon)
            if not targets:
                table.append(-1)
            else:
                if targets not in indexes:
                    indexes[targets] = len(states)
                    states.append(targets)
                table.append(indexes[targets])
    return byte_classes, table, accepting


# EN: Format each generated Limbo table without requiring large physical source lines.
# RU: Вывести таблицу Limbo короткими строками.
def array_source(name, values, width):
    rows = (", ".join(map(str, values[i:i + width])) for i in range(0, len(values), width))
    return name + " = array[] of {\n " + ",\n ".join(rows) + "\n};\n"


# EN: Optimize the existing Coco/R byte automaton when it needs no trailing-context offsets.
# RU: Ускорить готовый автомат Coco/R для грамматики без смещений контекста.
def compact_scanner(source):
    tables = re.search(
        r"^edges = array\[\] of \{\n(.*?)\n\};\n"
        r"finals = array\[(\d+)\] of \{ \* => 0 \};\n"
        r"((?:finals\[\d+\] = \d+;\n)+)", source, re.M | re.S,
    )
    if tables is None:
        raise RuntimeError("Coco/R scanner table anchors changed")
    edge_text, count, final_text = tables.groups()
    edges = [tuple(map(int, row.strip(",()").split(","))) for row in edge_text.splitlines()]
    if any(context for _, _, _, _, context in edges):
        return source
    finals = [0] * int(count)
    for index, token in re.findall(r"^finals\[(\d+)\] = (\d+);$", final_text, re.M):
        finals[int(index)] = int(token)
    byte_classes, table, accepting = deterministic_tables(edges, finals)
    width = max(byte_classes) + 1
    generated = (array_source("byteclass", byte_classes, 16) +
                 array_source("transitions", table, width) +
                 array_source("accepting", accepting, 16))
    source = source[:tables.start()] + generated + source[tables.end():]
    source, declarations = re.subn(r"^edges: array of \(int, int, int, int, int\);\nfinals: array of int;\n",
                                  "byteclass, transitions, accepting: array of int;\n", source, flags=re.M)
    source, helper = re.subn(r"^closure\(a: array of int\)\n\{.*?^\}\n\n", "", source, flags=re.M | re.S)
    loop = r"^ a := array\[len finals\].*?(?=^ if \(end <= scanpos\))"
    source, scanners = re.subn(loop, f""" state := 0;
 best := No_Sym;
 end := scanpos+1;
 p := scanpos;
 for (;;) {{
  if (accepting[state]) {{
   best = accepting[state];
   end = p;
  }}
  if (p >= len input) break;
  state = transitions[state * {width} + byteclass[fold(int input[p])]];
  if (state < 0) break;
  p++;
 }}
""", source, flags=re.M | re.S)
    if (declarations, helper, scanners) != (1, 1, 1):
        raise RuntimeError("Coco/R scanner loop anchors changed")
    return source


# EN: Partition the generated ASCII keywords by first byte. Keep original
# priority within each bucket so a duplicate spelling still selects the same token.
# RU: Сгруппировать сгенерированные ключевые слова ASCII по первому байту.
# Сохранить исходный приоритет совпадающих слов внутри каждой группы.
def index_keywords(source):
    table = re.search(r"^literals = array\[([0-9]+)\] of \(string,int\);\n"
                      r'((?:literals\[\d+\] = \("[A-Za-z]+",\d+\);\n)+)', source, re.M)
    if table is None:
        return source
    words = re.findall(r'literals\[\d+\] = \("([A-Za-z]+)",(\d+)\);', table[2])
    if len(words) != int(table[1]):
        return source
    buckets = [[] for _ in range(128)]
    for word, token in words:
        buckets[ord(word[0])].append((word, token))
    ordered = []
    offsets = []
    for bucket in buckets:
        offsets.append(len(ordered))
        ordered.extend(bucket)
    offsets.append(len(ordered))
    entries = [f'("{word}",{token})' for word, token in ordered]
    generated = array_source("literaloffset", offsets, 16) + array_source("literals", entries, 5)
    source = source[:table.start()] + generated + source[table.end():]
    source, declaration = re.subn(r"^literals: array of \(string, int\);$",
                                  "literals: array of (string, int);\nliteraloffset: array of int;",
                                  source, flags=re.M)
    original = """ text := LookAheadName();
 for (i := 0; i < len literals; i++) {
  (word, token) := literals[i];
  if (text == word) return token;
 }
 return best;
"""
    minimum = min(len(word) for word, _ in words)
    maximum = max(len(word) for word, _ in words)
    lookup = f""" if (S_NextLen >= {minimum} && S_NextLen <= {maximum}) {{
  initial := fold(int input[S_NextPos]);
  if (initial < {len(buckets)} && literaloffset[initial] != literaloffset[initial+1]) {{
   text := LookAheadName();
   for (i := literaloffset[initial]; i < literaloffset[initial+1]; i++) {{
    (word, token) := literals[i];
    if (text == word) return token;
   }}
  }}
 }}
 return best;
"""
    if declaration != 1 or source.count(original) != 1:
        raise RuntimeError("Coco/R keyword table anchors changed")
    return source.replace(original, lookup)


# EN: Build the selected grammar and publish a private scanner module on success.
# RU: Собрать выбранную грамматику и записать модуль сканера после успеха.
def main():
    """Generate one private module; reject changed upstream facade anchors explicitly.

    All paths come from command-line arguments. Generated files stay in the build
    directory; a generator failure or incompatible skeleton publishes no output.
    """
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--generator", required=True, type=Path)
    parser.add_argument("--frames", required=True, type=Path)
    parser.add_argument("--grammar", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args()
    grammar = args.grammar.resolve()
    name = grammar.read_text().split()[1]
    with tempfile.TemporaryDirectory(prefix="ide-cocor-") as directory:
        subprocess.run(
            [str(args.generator.resolve()), "--limbo", str(grammar)],
            cwd=directory,
            env=dict(os.environ, CRFRAMES=str(args.frames.resolve())),
            check=True,
        )
        source = (Path(directory) / (name.lower()[:6] + ".b")).read_text()
    anchor = " parse: fn(data: array of byte): int;\n"
    diagnostic = ' sys->fprint(sys->fildes(2), "%d:%d: syntax error %d (token %d)\\n", S_NextLine, S_NextCol, error_number, Sym);'
    if source.count(anchor) != 1 or source.count(diagnostic) != 1:
        raise RuntimeError("Coco/R scanner facade anchors changed")
    source = source.replace(
        anchor,
        anchor
        + " reset: fn(data: array of byte);\n resetat: fn(data: array of byte, first: int): int;\n next: fn(): (int, int, int);\n",
    ).replace(
        diagnostic,
        " # Incomplete editor input retains Errors without synchronous diagnostics.",
    )
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text("# Copyright (c) 2026 bhgv\n" + index_keywords(compact_scanner(source)) + FACADE)


if __name__ == "__main__":
    main()
