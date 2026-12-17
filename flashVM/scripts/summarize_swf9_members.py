#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
# EN: Compare Player 9 declaration evidence with CTest's actual results.
# RU: Сопоставлять проверки объявлений Player 9 с фактическими результатами CTest.
import argparse
from collections import Counter, defaultdict
import csv
from pathlib import Path
import sys
from xml.etree import ElementTree


STATES = ("passed", "failed", "skipped", "not-run", "unmapped")  # Stable output order for evidence states.
MEMBER = ("definition", "side", "kind", "member", "namespace")  # Exact identity across profile runs.


# EN: Read named cases and outcomes from one CTest JUnit file.
# RU: Прочитать имена проверок и их исходы из одного файла JUnit CTest.
def results(path):
    cases = {}
    for test in ElementTree.parse(path).iter("testcase"):
        name = test.attrib["name"]
        if test.find("failure") is not None or test.find("error") is not None:
            status = "failed"
        elif test.find("skipped") is not None or test.get("status") == "notrun":
            status = "skipped"
        elif test.get("status", "run") == "run":
            status = "passed"
        else:
            raise ValueError(f"Unknown CTest result for {name}: {test.get('status')}")
        if name in cases:
            raise ValueError(f"Repeated CTest case in {path}: {name}")
        cases[name] = status
    if not cases:
        raise ValueError(f"No CTest cases in {path}")
    return cases


# EN: Require both Flex variants for corpus evidence linked by its unoptimized test name.
# RU: Для ссылки на неоптимизированный тест корпуса учесть обе сборки Flex.
def case_status(name, cases):
    observed = [cases.get(name, "not-run")]
    if name.endswith("_false"):
        observed.append(cases.get(name[:-len("false")] + "true", "not-run"))
    return next(state for state in ("failed", "skipped", "not-run", "passed") if state in observed)


# EN: Classify a member, giving an observed failure precedence over another case's pass.
# RU: Классифицировать член, учитывая наблюдаемый отказ даже при наличии другого успешного теста.
def evidence_status(row, cases):
    names = {row["reference_case"], row.get("literal_case", "")} - {"", "unverified"}
    if not names:
        return "unmapped"
    observed = {case_status(name, cases) for name in names}
    return next(state for state in ("failed", "passed", "skipped", "not-run") if state in observed)


# EN: Read TSV rows and verify the columns needed by the selected operation.
# RU: Прочитать строки TSV и проверить столбцы, нужные для выбранной операции.
def read_matrix(path, required):
    with path.open(encoding="utf-8", newline="") as stream:
        reader = csv.DictReader(stream, delimiter="\t")
        columns = reader.fieldnames or []
        if not set(required).issubset(columns):
            raise ValueError(f"Invalid Player 9 matrix header in {path}")
        return columns, list(reader)


# EN: Save a reusable TSV with the original keys and their evidence status.
# RU: Сохранить TSV с исходными ключами и состоянием проверок.
def write_rows(path, columns, rows):
    with path.open("w", encoding="utf-8", newline="") as stream:
        writer = csv.DictWriter(stream, fieldnames=columns, delimiter="\t", lineterminator="\n")
        writer.writeheader()
        writer.writerows(rows)


# EN: Return exact declarations with passing evidence for a profile.
# RU: Вернуть точные объявления с успешной проверкой для профиля.
def passed(rows):
    return {tuple(row[field] for field in MEMBER) for row in rows if row["result"] == "passed"}


# EN: Print the package breakdown and save selected views of one profile's checked declarations.
# RU: Вывести сводку по пакетам и сохранить выбранные представления объявлений профиля.
def summarize(matrix, junit, annotated, unmapped, baseline):
    cases = results(junit)
    columns, rows = read_matrix(matrix, (*MEMBER, "reference_case"))
    prior = passed(read_matrix(baseline, (*MEMBER, "result"))[1]) if baseline else None
    packages = defaultdict(Counter)
    total = Counter()
    for row in rows:
        if row["kind"] == "definition":
            row["result"] = ""
            continue
        row["result"] = status = evidence_status(row, cases)
        package, _, member = row["definition"].partition("::")
        packages[package if member else "(global)"][status] += 1
        total[status] += 1
    print("package\tdeclared\t" + "\t".join(STATES))
    for package, counts in sorted(packages.items()):
        print(package, sum(counts.values()), *(counts[state] for state in STATES), sep="\t")
    print("total", sum(total.values()), *(total[state] for state in STATES), sep="\t")
    columns = [*columns, "result"]
    if annotated:
        write_rows(annotated, columns, rows)
    if unmapped:
        gaps = [row for row in rows if row["result"] == "unmapped"]
        counts = Counter(row["definition"] for row in gaps)
        gaps.sort(key=lambda row: (-counts[row["definition"]], *(row[field] for field in MEMBER)))
        write_rows(unmapped, columns, gaps)
    if prior is not None:
        current = passed(rows)
        lost = prior - current
        print(f"New passes: {len(current - prior)}, lost passes: {len(lost)}", file=sys.stderr)
        for key in sorted(lost):
            print("Lost pass: " + "\t".join(key), file=sys.stderr)
        return 1 if lost else 0
    return 0


# EN: Use a matrix and JUnit results from the same configured build.
# RU: Использовать матрицу и результаты JUnit из одной настроенной сборки.
def main():
    parser = argparse.ArgumentParser(description="Summarize observed Player 9 member evidence")
    parser.add_argument("--matrix", type=Path, required=True)
    parser.add_argument("--junit", type=Path, required=True)
    parser.add_argument("--annotated", type=Path, help="Optional TSV output with an added result column")
    parser.add_argument("--unmapped", type=Path, help="Optional TSV of gaps ordered by pending members per definition")
    parser.add_argument("--baseline", type=Path, help="Fail if a passed member from this profile's prior annotated TSV is lost")
    args = parser.parse_args()
    return summarize(args.matrix, args.junit, args.annotated, args.unmapped, args.baseline)


if __name__ == "__main__":
    raise SystemExit(main())
