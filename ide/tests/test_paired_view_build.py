# Copyright (c) 2026 bhgv
"""Verify the paired view's host compiler orchestration.
Проверить последовательность вызовов компилятора парного представления.
"""

from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import build_paired_view


# EN: Check the tools called for one symbolized compilation unit.
# RU: Проверить инструменты, вызванные сборкой одной единицы с отладочными метками.
class PairedViewBuildTests(unittest.TestCase):
    # EN: Wait for each tool to finish and let the optimizer verify the original FIR.
    # RU: Дождаться завершения инструментов и проверить исходный FIR в оптимизаторе.
    def test_compiles_without_a_per_tool_deadline(self):
        with TemporaryDirectory() as temporary:
            work = Path(temporary)
            source = work / "desktop-scene.as"
            ir = work / "scene.fir"
            optimized = work / "scene.opt.fir"
            obj = work / "scene.swo"
            ir.write_bytes(b"module @ide_view\n")
            as2 = work / "as2_viewc"
            fir = work / "fir"
            with patch.object(subprocess, "run", return_value=subprocess.CompletedProcess((), 0)) as run:
                build_paired_view.compile_view_object(source, ir, optimized, obj, 7, as2, fir)

            commands = [args[0] for args, _ in run.call_args_list]
            self.assertEqual(commands, [
                (as2, "--trace", source, ir),
                (fir / "fir1_opt", ir, optimized),
                (fir / "fir1", "object", optimized, obj, "7"),
            ])
            for args, kwargs in run.call_args_list:
                self.assertIsNone(kwargs.get("timeout"), args[0])
            self.assertEqual(ir.read_bytes(), b"module @desktop_scene\n")
