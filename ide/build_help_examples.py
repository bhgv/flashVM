# Copyright (c) 2026 bhgv
"""Build the AS3 help examples. / Собрать запускаемые примеры справки AS3."""

from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory

SOURCES = Path(__file__).with_name("reference") / "as3" / "examples"  # Exact source shown in help / исходник справки.
EXAMPLES = {  # API page, document class and expected trace / статья, класс документа и ожидаемый trace.
    "Array.sort": ("ArraySort", "Array.sort: 20,10,3"),
    "flash.utils.ByteArray.readUTFBytes": ("ReadUTFBytes", "ByteArray: IDE"),
    "flash.display.Graphics.beginFill": ("GraphicsFill", "Graphics: rectangle 80"),
    "flash.utils.Timer.start": ("TimerOnce", "Timer: 1"),
    "flash.events.EventDispatcher.dispatchEvent": ("DispatchExample", "Event: complete, accepted=false"),
    "flash.display.MovieClip.gotoAndStop": ("TimelineExample", "Timeline: 1/1"),
    "flash.text.TextField.setTextFormat": ("FormatText", "TextField: Draft 5 true"),
}


# EN: Compile all curated examples using the supplied DisVM and its companion module.
# RU: Собрать отобранные примеры указанной DisVM и её модулем.
def compile_examples(disvm, builder, mode, staging):
    with TemporaryDirectory(prefix="help-movies-", dir=staging) as temporary:
        work = Path(temporary)
        names = [name for name, _ in EXAMPLES.values()]
        for name in names:
            shutil.copyfile(SOURCES / f"{name}.as3", work / f"{name}.as3")
        (work / "examples.txt").write_text("\n".join(names) + "\n", encoding="ascii")
        subprocess.run((*disvm, "--native-spawn", mode, builder), cwd=work, check=True)
        return {name: (work / f"{name}.swf").read_bytes() for name in names}
