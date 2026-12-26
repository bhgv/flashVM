# Copyright (c) 2026 bhgv
"""Executable help contract catalog / Каталог исполняемых примеров справки."""
from pathlib import Path
import re
from build_help_examples import EXAMPLES, SOURCES

ROOT = Path(__file__).resolve().parents[1]
WORKFLOW = ROOT / "ide/examples/help-workflow"
COURSE = ROOT / "ide/as3/course"


# EN: Register authored examples with explicit expected observable output, not fragments.
# RU: Зарегистрировать авторские примеры с явным ожидаемым выводом, а не фрагменты.
def executable_cases(registry):
    cases = [
        (WORKFLOW / "HelpAS1.as1", "as1", "HELP AS1 RUN", "41"),
        (WORKFLOW / "HelpAS2.as2", "as2", "HELP AS2 RUN", "42"),
        (WORKFLOW / "HelpAS3.as3", "as3", "class HelpAS3", "HELP AS3 RUN"),
        (WORKFLOW / "HelpLimbo.b", "limbo", "implement HelpLimbo;", "HELP LIMBO RUN"),
        (WORKFLOW / "avm1-project/IncludeAS1.as1", "as1", "trace(answer)", "95"),
        (WORKFLOW / "avm1-project/IncludeAS2.as2", "as2", "trace(answer + 1)", "96"),
        (WORKFLOW / "LongHelp.as2", "as2", "var answer", "2551"),
        (WORKFLOW / "limbo-project/HelpProject.b", "limbo", "implement HelpProject;", "Project value: 73"),
        (COURSE / "Hello.as3", "as3", "class Hello", "32.5"),
        (COURSE / "Steps.as3", "as3", "class Steps", "0.666"),
        (COURSE / "ProgressDemo.as3", "as3", "class ProgressDemo", "ProgressDemo ready"),
    ]
    cases.extend((SOURCES / f"{name}.as3", "as3", f"class {name}", output)
                 for name, output in EXAMPLES.values())
    result = []
    for path, language, sourcecheck, output in cases:
        candidates = registry.linked(path.relative_to(ROOT).as_posix(), "en")
        if not candidates:
            raise ValueError(f"Missing executable help source: {path}")
        preview = candidates[0][1]
        key = Path(preview).stem
        project = registry.projects.get(key)
        name = path.name if project is None else project[0]
        if language == "limbo" and project is not None:
            name = Path(name).name
        result.append((key, name, language, sourcecheck, output, int(project is not None)))
    return result
