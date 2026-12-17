#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
# EN: Compare Player 9 declaration evidence with CTest's actual results.
# RU: Сопоставлять проверки объявлений Player 9 с фактическими результатами CTest.
import argparse
from collections import Counter, defaultdict
import csv
from pathlib import Path
from xml.etree import ElementTree


STATES = ("passed", "failed", "skipped", "not-run", "unmapped")  # Stable output order for evidence states.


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


# EN: Print a package breakdown and optionally write the original rows with their observed states.
# RU: Вывести сводку по пакетам и при необходимости записать строки с наблюдаемыми состояниями.
def summarize(matrix, junit, annotated):
    cases = results(junit)
    with matrix.open(encoding="utf-8", newline="") as stream:
        reader = csv.DictReader(stream, delimiter="\t")
        columns = reader.fieldnames or []
        if not {"definition", "kind", "reference_case"}.issubset(columns):
            raise ValueError(f"Invalid Player 9 matrix header in {matrix}")
        rows = list(reader)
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
    if annotated:
        with annotated.open("w", encoding="utf-8", newline="") as stream:
            writer = csv.DictWriter(stream, fieldnames=[*columns, "result"], delimiter="\t", lineterminator="\n")
            writer.writeheader()
            writer.writerows(rows)


# EN: Use a matrix and JUnit results from the same configured build.
# RU: Использовать матрицу и результаты JUnit из одной настроенной сборки.
def main():
    parser = argparse.ArgumentParser(description="Summarize observed Player 9 member evidence")
    parser.add_argument("--matrix", type=Path, required=True)
    parser.add_argument("--junit", type=Path, required=True)
    parser.add_argument("--annotated", type=Path, help="Optional TSV output with an added result column")
    args = parser.parse_args()
    summarize(args.matrix, args.junit, args.annotated)


if __name__ == "__main__":
    main()
