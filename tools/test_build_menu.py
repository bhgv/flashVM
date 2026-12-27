"""Exercise engine discovery, five CLI choices and interactive selection."""

import contextlib
import importlib.util
import io
import os
import runpy
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("workspace_menu", ROOT / "build-menu.py")
menu = importlib.util.module_from_spec(spec)
spec.loader.exec_module(menu)


class MenuTests(unittest.TestCase):
    """A menu probe is read-only; actual engine acceptance uses separate builds."""

    def test_list_backends(self):
        """Discovery must work even when optional Meson/make binaries are absent."""
        result = subprocess.run(
            ["python3", str(ROOT / "build-menu.py"), "--list-backends"],
            capture_output=True,
            universal_newlines=True,
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        for name in ["cmake", "meson", "make", "mk", "auto"]:
            self.assertIn(name, result.stdout)

    def test_all_five_choices_reach_the_launcher(self):
        """Dry-run preserves the explicit choice without needing to install that tool."""
        for name in ["cmake", "meson", "make", "mk", "auto"]:
            result = subprocess.run(
                [
                    "python3",
                    str(ROOT / "build-menu.py"),
                    "--projects",
                    "linker",
                    "--backend",
                    name,
                    "--dry-run",
                ],
                capture_output=True,
                universal_newlines=True,
            )
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertIn("--backend " + name, result.stdout)

    def test_explicit_all_builds_without_prompting(self):
        """Both explicit all spellings select the same projects without a terminal."""
        for script in ("build-menu.py", "build_menu.py"):
            outputs = []
            for options in (["all"], ["--projects", "all"]):
                with self.subTest(script=script, options=options):
                    result = subprocess.run(
                        ["python3", str(ROOT / script), *options, "--dry-run"],
                        stdin=subprocess.DEVNULL,
                        capture_output=True,
                        universal_newlines=True,
                    )
                    self.assertEqual(result.returncode, 0, result.stderr)
                    self.assertIn("--projects " + ",".join(menu.selection("all")), result.stdout)
                    outputs.append(result.stdout)
            self.assertEqual(outputs, [outputs[0]] * 2)

    # EN: Empty Enter defaults only the selection, preserving every subsequent prompt.
    # RU: Пустой Enter задаёт только выбор компонентов, остальные вопросы сохраняются.
    def test_no_arguments_opens_menu_with_all_default(self):
        for script in ("build-menu.py", "build_menu.py"):
            with self.subTest(script=script), patch.dict(os.environ, {"EMU_EXECUTABLE": ""}), \
                    contextlib.redirect_stdout(io.StringIO()) as output, \
                    patch.object(menu.sys.stdin, "isatty", return_value=True), \
                    patch.object(menu.sys, "argv", [str(ROOT / script), "--dry-run"]), \
                    patch("builtins.input", side_effect=["", "", "3", "y", "1", "7", "", "y"]) as read:
                with self.assertRaises(SystemExit) as result:
                    runpy.run_path(str(ROOT / script), run_name="__main__")
                self.assertEqual(result.exception.code, 0)
                self.assertEqual(read.call_count, 8)
                self.assertIn("--projects " + ",".join(menu.selection("all")), output.getvalue())
                self.assertIn("--jobs 7", output.getvalue())
                self.assertIn("--vm-profiles agg,player", output.getvalue())
                self.assertIn("--tests", output.getvalue())

    # EN: A non-terminal call needs an explicit unattended selection.
    # RU: Вызов без терминала требует явного выбора без вопросов.
    def test_implicit_menu_without_terminal_rejects(self):
        with contextlib.redirect_stderr(io.StringIO()) as errors, patch.object(
            menu.sys.stdin, "isatty", return_value=False
        ), patch.object(menu.subprocess, "call") as run:
            with self.assertRaises(SystemExit) as result:
                menu.main([])
            self.assertEqual(result.exception.code, 2)
            self.assertIn("--projects all", errors.getvalue())
            run.assert_not_called()

    def test_interactive_choice_and_default(self):
        """Displayed numbering maps mk to 4 and empty input to auto."""
        with contextlib.redirect_stdout(io.StringIO()), patch("builtins.input", return_value="4"):
            self.assertEqual(menu.choose_backend(), "mk")
        with contextlib.redirect_stdout(io.StringIO()), patch("builtins.input", return_value=""):
            self.assertEqual(menu.choose_backend(), "auto")

    def test_incompatible_selection_reprompts(self):
        """The screenshot's all/mk choice must never reach the builder."""
        projects = menu.selection("all")
        with contextlib.redirect_stdout(io.StringIO()), patch(
            "builtins.input", side_effect=["4", "1", "1"]
        ):
            selected, backend = menu.choose_compatible_backend(projects)
        self.assertEqual(selected, projects)
        self.assertEqual(backend, "cmake")

    def test_native_reselection_is_explicit(self):
        """Switching components requires an explicit user choice."""
        with contextlib.redirect_stdout(io.StringIO()), patch(
            "builtins.input", side_effect=["4", "2", "2,4,15,16"]
        ):
            selected, backend = menu.choose_compatible_backend(menu.selection("all"))
        self.assertEqual(backend, "mk")
        self.assertEqual(selected, ["compilers", "linker", "mk", "iyacc"])

    def test_native_menu_skips_unavailable_options(self):
        """A valid mk build asks neither for tests nor for an IDE example."""
        with contextlib.redirect_stdout(io.StringIO()), patch.object(
            menu.sys.stdin, "isatty", return_value=True
        ), patch("builtins.input", side_effect=["2,4", "4", ""]), patch.object(
            menu.subprocess, "call", return_value=0
        ) as run:
            self.assertEqual(menu.main(["--menu"]), 0)
        command = run.call_args[0][0]
        self.assertIn("mk", command)
        self.assertNotIn("--tests", command)
        self.assertNotIn("--demo", command)

    def test_invalid_cli_rejected_before_launch(self):
        """CLI errors identify every unsupported part without spawning Bash."""
        with contextlib.redirect_stderr(io.StringIO()) as errors, patch.object(
            menu.subprocess, "call"
        ) as run:
            with self.assertRaises(SystemExit) as failure:
                menu.main(["--projects", "all", "--backend", "mk", "--tests", "--demo"])
        self.assertEqual(failure.exception.code, 2)
        self.assertIn("vm", errors.getvalue())
        self.assertIn("--tests/--demo", errors.getvalue())
        run.assert_not_called()

    def test_native_tool_tests_are_supported(self):
        """All three source-built tools can be tested through mk without CMake."""
        menu.validate_backend("mk", ["mk", "iyacc", "limbo-bootstrap"], tests=True)
        with contextlib.redirect_stdout(io.StringIO()), patch.object(
            menu.sys.stdin, "isatty", return_value=True
        ), patch("builtins.input", side_effect=["14,15,16", "4", "", "y"]), patch.object(
            menu.subprocess, "call", return_value=0
        ) as run:
            self.assertEqual(menu.main(["--menu"]), 0)
        self.assertIn("--tests", run.call_args[0][0])

    def test_no_emu_does_not_offer_demo(self):
        """A full interactive selection must not invite an unavailable demo."""
        with patch.dict(os.environ, {"EMU_EXECUTABLE": ""}), contextlib.redirect_stdout(
            io.StringIO()
        ) as output, patch.object(menu.sys.stdin, "isatty", return_value=True), patch(
            "builtins.input", side_effect=["all", "", "", "", "y"]
        ), patch.object(
            menu.subprocess, "call", return_value=0
        ) as run:
            self.assertEqual(menu.main(["--menu"]), 0)
        self.assertNotIn("--demo", run.call_args[0][0])
        self.assertIn("Dis/.sbl", output.getvalue())

    def test_all_defaults_builds_actual_windowed_jit(self):
        """Typing all and Enter must request a real player, not only a console library."""
        with contextlib.redirect_stdout(io.StringIO()), patch.object(
            menu.sys.stdin, "isatty", return_value=True
        ), patch("builtins.input", side_effect=["all", "", "", "", ""]), patch.object(
            menu.subprocess, "call", return_value=0
        ) as run, patch.object(
            menu, "show_products", return_value=0
        ):
            self.assertEqual(menu.main(["--menu"]), 0)
        command = run.call_args[0][0]
        self.assertIn("--player", command)
        self.assertIn("disvm-runtime", command[command.index("--projects") + 1])
        self.assertEqual(command[command.index("--vm-profiles") + 1], "player")
        self.assertNotIn("--no-install", command)
        self.assertNotIn("--no-player", command)

    def test_menu_exposes_both_windowed_variants(self):
        """A menu selection builds both interpreter and JIT instead of overwriting one."""
        args = menu.argparse.Namespace(player=False, no_player=False, vm_profiles=None)
        with contextlib.redirect_stdout(io.StringIO()), patch("builtins.input", return_value="3"):
            menu.choose_presentation(args)
        self.assertEqual(args.vm_profiles, "agg,player")
        self.assertTrue(args.player)

    def test_interactive_menu_passes_clutter_sdk_as_one_argument(self):
        """The user picks a number and a prepared SDK path, including spaces."""
        with tempfile.TemporaryDirectory(prefix="Clutter SDK ") as temporary:
            sdk = Path(temporary)
            (sdk / "clutter3d-source.json").write_text("{}")
            with contextlib.redirect_stdout(io.StringIO()), patch.object(
                menu.sys.stdin, "isatty", return_value=True
            ), patch("builtins.input", side_effect=["1", "", "5", str(sdk), "", ""]), patch.object(
                menu.subprocess, "call", return_value=0
            ) as run, patch.object(menu, "show_products", return_value=0):
                self.assertEqual(menu.main(["--menu"]), 0)
        command = run.call_args.args[0]
        self.assertEqual(command[command.index("--frontend") + 1], "clutter3d")
        self.assertEqual(command[command.index("--clutter-sdk") + 1], str(sdk.resolve()))

    # EN: Check both managed choices, including overriding a supplied SDK.
    # RU: Проверить оба профиля сборки из исходников и отмену заданного SDK.
    def test_clutter_menu_builds_selected_renderer(self):
        for choice, renderer in (("", "glx"), ("2", "gles2")):
            with self.subTest(renderer=renderer):
                override = "/external/sdk" if choice else ""
                with patch.dict(os.environ, {"FVM_CLUTTER3D_SDK": override}), contextlib.redirect_stdout(
                    io.StringIO()
                ), patch.object(menu.sys.stdin, "isatty", return_value=True), patch(
                    "builtins.input", side_effect=["1", "", "5", choice, "", ""]
                ), patch.object(menu.subprocess, "call", return_value=0) as run, patch.object(
                    menu, "show_products", return_value=0
                ):
                    self.assertEqual(menu.main(["--menu"]), 0)
                command = run.call_args.args[0]
                self.assertEqual(command[command.index("--clutter-renderer") + 1], renderer)
                self.assertEqual(command[command.index("--clutter-sdk") + 1], "")

    def test_clutter_sdk_back_returns_to_frontend_options(self):
        """An incomplete SDK choice can switch to fb without launching a builder."""
        args = menu.argparse.Namespace(vm_profiles=None)
        with patch.dict(os.environ, {"FVM_CLUTTER3D_SDK": ""}), contextlib.redirect_stdout(
            io.StringIO()
        ), patch("builtins.input", side_effect=["5", "q", "6"]):
            menu.choose_presentation(args)
        self.assertEqual((args.frontend, args.vm_profiles), ("fb", "player"))
        self.assertIsNone(args.clutter_sdk)

    # EN: The optional SDL3 GPU frontend reaches the native builder without extra input.
    # RU: Пункт SDL3 GPU передаётся сборщику без дополнительных параметров меню.
    def test_sdl3_gpu_build_menu(self):
        with contextlib.redirect_stdout(io.StringIO()), patch.object(
            menu.sys.stdin, "isatty", return_value=True
        ), patch("builtins.input", side_effect=["1", "", "7", "", ""]), patch.object(
            menu.subprocess, "call", return_value=0
        ) as run, patch.object(menu, "show_products", return_value=0):
            self.assertEqual(menu.main(["--menu"]), 0)
        command = run.call_args.args[0]
        self.assertEqual(command[command.index("--frontend") + 1], "sdl3-gpu")

    def test_installed_native_frontends_launch_without_shell(self):
        """Start Clutter directly and pass the explicitly chosen fb/input paths."""
        with tempfile.TemporaryDirectory(prefix="FlashVM packages ") as temporary:
            out = Path(temporary)
            args = menu.argparse.Namespace(out=temporary, no_install=False)
            cases = [
                ("clutter3d", "flashvm_example_clutter3d_layers", ["20"], []),
                ("sdl3-gpu", "flashvm_example_sdl3_gpu", ["24"], []),
                ("fb", "flashvm_example_linux_fb", ["21", "", "2", "/dev/mouse"],
                 ["--fb", "/dev/fb0", "--mouse", "/dev/mouse"]),
            ]
            for provider, binary, replies, expected in cases:
                with self.subTest(provider=provider):
                    program = out / "flashvm" / f"agg-{provider}-jit" / binary
                    program.parent.mkdir(parents=True)
                    program.touch()
                    with contextlib.redirect_stdout(io.StringIO()), patch.object(
                        menu.sys, "platform", "linux"
                    ), patch("builtins.input", side_effect=replies), patch.object(
                        menu.subprocess, "call", return_value=0
                    ) as run:
                        self.assertEqual(menu.show_products(args, "/bin/bash", True), 0)
                    run.assert_called_once_with([str(program), *expected], cwd=program.parent)

    # EN: Open both installed renderer builds through separate menu entries.
    # RU: Запустить обе установленные сборки через разные пункты меню.
    def test_installed_clutter_renderers_have_separate_entries(self):
        with tempfile.TemporaryDirectory() as temporary:
            out = Path(temporary)
            programs = {}
            for key, renderer in (("20", "glx"), ("23", "gles2")):
                program = out / "flashvm" / f"agg-clutter3d-{renderer}-jit" / "flashvm_example_clutter3d_layers"
                program.parent.mkdir(parents=True)
                program.touch()
                programs[key] = program
            args = menu.argparse.Namespace(out=temporary, no_install=False)
            for key, program in programs.items():
                with self.subTest(key=key), contextlib.redirect_stdout(io.StringIO()), patch(
                    "builtins.input", side_effect=[key, ""]
                ), patch.object(menu.subprocess, "call", return_value=0) as run:
                    self.assertEqual(menu.show_products(args, "/bin/bash", True), 0)
                run.assert_called_once_with([str(program)], cwd=program.parent)

    def test_installed_console_launches_packaged_swf(self):
        """The console item stays usable even without any graphical package."""
        with tempfile.TemporaryDirectory() as temporary:
            out = Path(temporary)
            package = out / "flashvm/no-graphics-headless"
            package.mkdir(parents=True)
            (package / "flashvm-console").touch()
            (package / "constant.swf").touch()
            args = menu.argparse.Namespace(out=temporary, no_install=False)
            with contextlib.redirect_stdout(io.StringIO()), patch(
                "builtins.input", side_effect=["22", ""]
            ), patch.object(menu.subprocess, "call", return_value=0) as run:
                self.assertEqual(menu.show_products(args, "/bin/bash", True), 0)
            run.assert_called_once_with(
                [str(package / "flashvm-console"), str(package / "constant.swf")], cwd=package
            )

    def test_advanced_menu_settings_need_no_switches(self):
        """Jobs, paths with spaces, config and installation are editable interactively."""
        args = menu.argparse.Namespace(
            jobs=2,
            config="Release",
            build_root=None,
            out=None,
            no_install=False,
            vm_profiles="player",
            dry_run=False,
        )
        answers = [
            "y",
            "1",
            "8",
            "2",
            "Debug",
            "3",
            "build with spaces",
            "4",
            "products with spaces",
            "5",
            "y",
            "",
        ]
        with contextlib.redirect_stdout(io.StringIO()), patch(
            "builtins.input", side_effect=answers
        ):
            menu.choose_settings(args)
        self.assertEqual(args.jobs, 8)
        self.assertEqual(args.config, "Debug")
        self.assertEqual(args.build_root, "build with spaces")
        self.assertEqual(args.out, "products with spaces")
        self.assertFalse(args.no_install)

    def test_success_menu_launches_checks_then_window(self):
        """The installed launchers are directly selectable without typing paths or switches."""
        with tempfile.TemporaryDirectory() as temporary:
            prefix = Path(temporary)
            (prefix / "flashvm").mkdir()
            (prefix / "run-checks.sh").write_text("#!/bin/sh\nexit 0\n")
            (prefix / "flashvm/run-demo.sh").write_text("#!/bin/sh\nexit 0\n")
            args = menu.argparse.Namespace(out=temporary, no_install=False)
            with contextlib.redirect_stdout(io.StringIO()), patch(
                "builtins.input", return_value="3"
            ), patch.object(menu.subprocess, "call", return_value=0) as run:
                self.assertEqual(menu.show_products(args, "/bin/bash", True), 0)
            self.assertEqual(
                run.call_args_list[0].args[0], ["/bin/bash", str(prefix / "run-checks.sh")]
            )
            self.assertEqual(
                run.call_args_list[1].args[0],
                ["/bin/bash", str(prefix / "run-checks.sh"), "--window"],
            )

    def test_failed_build_does_not_offer_stale_products(self):
        """An error must propagate without presenting older installed products as a success."""
        with contextlib.redirect_stdout(io.StringIO()), patch.object(
            menu.subprocess, "call", return_value=7
        ), patch.object(menu, "show_products") as products:
            self.assertEqual(menu.main(["--projects", "vm"]), 7)
        products.assert_not_called()

    def test_menu_launches_native_ide_without_switches(self):
        """Native Dis and IDE examples are real post-build menu choices."""
        with tempfile.TemporaryDirectory() as temporary:
            prefix = Path(temporary)
            (prefix / "disvm-runtime").mkdir()
            (prefix / "run-checks.sh").write_text("#!/bin/sh\nexit 0\n")
            (prefix / "disvm-runtime/run-editor.sh").write_text("#!/bin/sh\nexit 0\n")
            args = menu.argparse.Namespace(out=temporary, no_install=False)
            with contextlib.redirect_stdout(io.StringIO()), patch(
                "builtins.input", return_value="5"
            ), patch.object(menu.subprocess, "call", return_value=0) as run:
                self.assertEqual(menu.show_products(args, "/bin/bash", True), 0)
            self.assertEqual(
                run.call_args[0][0], ["/bin/bash", str(prefix / "disvm-runtime/run-editor.sh")]
            )

    def test_desktop_is_visible_without_general_checker(self):
        """The real desktop launcher is discoverable even without run-checks.sh."""
        with tempfile.TemporaryDirectory() as temporary:
            prefix = Path(temporary)
            package = prefix / "desktop-ide"
            package.mkdir()
            script = package / "run-desktop-ide.sh"
            script.write_text("#!/bin/sh\nexit 0\n")
            args = menu.argparse.Namespace(out=temporary, no_install=False)
            output = io.StringIO()
            with contextlib.redirect_stdout(output), patch(
                "builtins.input", side_effect=["8", ""]
            ), patch.dict(menu.os.environ, {"FVM_EDITOR_FONT": ""}), patch.object(
                menu.subprocess, "call", return_value=0
            ) as run:
                status = menu.show_products(args, "/bin/bash", True)
            if status or run.call_args[0][0] != ["/bin/bash", str(script)]:
                self.fail("menu 8 did not launch the actual MovieClip desktop without a checker")
            if "8 — IDE MovieClip" not in output.getvalue() or "9 — " in output.getvalue():
                self.fail("menu must show only the paired desktop")


    def test_cli_products_show_desktop_and_examples(self):
        """Explicit --projects builds still print all real installed entry paths."""
        with tempfile.TemporaryDirectory() as temporary:
            prefix = Path(temporary)
            package = prefix / "desktop-ide"
            package.mkdir()
            (package / "run-desktop-ide.sh").write_text("#!/bin/sh\nexit 0\n")
            runtime = prefix / "disvm-runtime"
            runtime.mkdir()
            for name in ("run-desktop-lifecycle.sh", "run-desktop-pointer.sh"):
                (runtime / name).write_text("#!/bin/sh\nexit 0\n")
            args = menu.argparse.Namespace(out=temporary, no_install=False)
            output = io.StringIO()
            with contextlib.redirect_stdout(output), patch(
                "builtins.input", side_effect=RuntimeError("unexpected prompt")
            ):
                status = menu.show_products(args, "/bin/bash", False)
            if status or any(
                name not in output.getvalue()
                for name in ("run-desktop-ide.sh", "run-desktop-lifecycle.sh", "run-desktop-pointer.sh")
            ):
                self.fail("noninteractive build hid the new application paths")


    def test_explicit_desktop_launch_preserves_literal_document(self):
        """--launch does not ask questions or route to the older editor."""
        with tempfile.TemporaryDirectory() as temporary:
            prefix = Path(temporary)
            package = prefix / "desktop-ide"
            package.mkdir()
            script = package / "run-desktop-ide.sh"
            script.write_text("#!/bin/sh\nexit 0\n")
            args = menu.argparse.Namespace(
                out=temporary, no_install=False, launch="desktop", document="source Я;$(false).b"
            )
            with contextlib.redirect_stdout(io.StringIO()), patch(
                "builtins.input", side_effect=RuntimeError("unexpected prompt")
            ), patch.dict(menu.os.environ, {"FVM_EDITOR_FONT": ""}), patch.object(
                menu.subprocess, "call", return_value=7
            ) as run:
                status = menu.show_products(args, "/bin/bash", False)
            if status != 7 or run.call_args[0][0] != [
                "/bin/bash",
                str(script),
                "--document",
                args.document,
            ]:
                self.fail("explicit desktop launch changed argv or concealed the runtime status")


    def test_missing_desktop_does_not_silently_fall_back(self):
        """An old SDK must report its missing desktop instead of showing old features."""
        with tempfile.TemporaryDirectory() as temporary:
            prefix = Path(temporary)
            package = prefix / "disvm-editor"
            package.mkdir()
            (package / "run-desktop-ide.sh").write_text("#!/bin/sh\nexit 0\n")
            args = menu.argparse.Namespace(out=temporary, no_install=False, launch="desktop")
            with contextlib.redirect_stdout(io.StringIO()), patch.object(
                menu.subprocess, "call"
            ) as run:
                status = menu.show_products(args, "/bin/bash", False)
            direct = subprocess.run(["sh", str(ROOT / "8.sh"), "--out", temporary],
                                    capture_output=True, text=True)
            if status != 2 or run.called or direct.returncode != 1:
                self.fail("missing desktop silently launched the old IDE")

    def test_launch_rejects_disabled_installation_before_build(self):
        """A requested installed application cannot silently vanish under --no-install."""
        with contextlib.redirect_stderr(io.StringIO()), patch.object(menu.subprocess, "call") as run:
            try:
                menu.main(["--projects", "desktop-ide", "--launch", "desktop", "--no-install"])
            except SystemExit as error:
                if error.code != 2 or run.called:
                    self.fail("invalid launch reached a build or returned the wrong parser status")
            else:
                self.fail("--launch and --no-install were accepted together")

    def test_document_requires_a_graphical_launch(self):
        """A source path must not be silently dropped for a portable tutorial."""
        with contextlib.redirect_stderr(io.StringIO()), patch.object(menu.subprocess, "call") as run:
            try:
                menu.main(["--projects", "disvm-runtime", "--launch", "pointer", "--document", "source.b"])
            except SystemExit as error:
                if error.code != 2 or run.called:
                    self.fail("unsupported document argument reached the builder")
            else:
                self.fail("non-graphical launch silently accepted --document")

    def test_session_clipboard_client_is_a_visible_menu_entry(self):
        """New portable clients must be integrated with the same public launch path."""
        with tempfile.TemporaryDirectory() as temporary:
            prefix = Path(temporary)
            package = prefix / "disvm-runtime"
            package.mkdir()
            script = package / "run-desktop-clipboard.sh"
            script.write_text("#!/bin/sh\nexit 0\n")
            args = menu.argparse.Namespace(out=temporary, no_install=False)
            with contextlib.redirect_stdout(io.StringIO()), patch("builtins.input", return_value="12"), patch.object(
                menu.subprocess, "call", return_value=0
            ) as run:
                status = menu.show_products(args, "/bin/sh", True)
            if status or run.call_args[0][0] != ["/bin/sh", str(script)]:
                self.fail("session clipboard client was installed but hidden from menu 12")

    def test_menu_launches_standard_modules_without_switches(self):
        """The retained-library tutorial is available from the post-build menu."""
        with tempfile.TemporaryDirectory() as temporary:
            prefix = Path(temporary)
            (prefix / "disvm-runtime").mkdir()
            (prefix / "run-checks.sh").write_text("#!/bin/sh\nexit 0\n")
            (prefix / "disvm-runtime/run-modules.sh").write_text("#!/bin/sh\nexit 0\n")
            args = menu.argparse.Namespace(out=temporary, no_install=False)
            with contextlib.redirect_stdout(io.StringIO()), patch(
                "builtins.input", return_value="7"
            ), patch.object(menu.subprocess, "call", return_value=0) as run:
                status = menu.show_products(args, "/bin/bash", True)
            if status != 0 or run.call_args[0][0] != [
                "/bin/bash",
                str(prefix / "disvm-runtime/run-modules.sh"),
            ]:
                raise RuntimeError("menu did not launch the retained-library tutorial")

    def test_backend_number_six_is_not_a_launch_menu_choice(self):
        """The six post-build actions must not extend the separate five-engine selector."""
        with contextlib.redirect_stdout(io.StringIO()), patch(
            "builtins.input", side_effect=["6", ""]
        ):
            self.assertEqual(menu.choose_backend(), "auto")

    def test_missing_override_is_reported(self):
        """An invalid CMAKE override is not displayed as a detected system CMake."""
        with patch.dict(os.environ, {"CMAKE": "/missing-test-path/cmake"}):
            self.assertIn("не найден", dict(menu.backend_status())["cmake"])

    def test_numeric_component_selection(self):
        """Keep ASCII number selection compatible with Python before str.isascii."""
        self.assertEqual(menu.selection("2,4"), ["compilers", "linker"])


    def test_envelope_demo_discovery_from_host_package(self):
        """The standalone codec demo is visible even without an IDE runtime."""
        with tempfile.TemporaryDirectory() as directory:
            package = Path(directory) / "disvm-host"
            package.mkdir()
            script = package / "run-dis64-envelope.sh"
            script.write_text("#!/bin/sh\nexit 0\n")
            entries = menu.product_entries(Path(directory))
            if "13" not in entries or entries["13"][0] != "envelope" or entries["13"][3]:
                self.fail("structural Dis64 demo missing or mislabeled graphical")

    def test_envelope_launch_preserves_tool_status_without_document(self):
        """A codec demo has no editor/font arguments and returns the real status."""
        with tempfile.TemporaryDirectory() as directory:
            package = Path(directory) / "disvm-runtime"
            package.mkdir()
            script = package / "run-dis64-envelope.sh"
            script.write_text('#!/bin/sh\n[ "$#" -eq 0 ] || exit 99\nexit 17\n')
            args = menu.argparse.Namespace(out=directory, no_install=False,
                                          launch="envelope", document="ignored Я;$(false).b")
            with contextlib.redirect_stdout(io.StringIO()):
                status = menu.show_products(args, "/bin/bash", False)
            if status != 17:
                self.fail("codec launcher changed argv or concealed its failure")


    def test_pilot_demo_discovery_from_host_package(self):
        """The standalone codec demo is visible even without an IDE runtime."""
        with tempfile.TemporaryDirectory() as directory:
            package = Path(directory) / "disvm-host"
            package.mkdir()
            script = package / "run-dis64-pilot.sh"
            script.write_text("#!/bin/sh\nexit 0\n")
            entries = menu.product_entries(Path(directory))
            if "14" not in entries or entries["14"][0] != "pilot" or entries["14"][3]:
                self.fail("semantic Dis64 demo missing or mislabeled graphical")

    def test_pilot_launch_preserves_tool_status_without_document(self):
        """A codec demo has no editor/font arguments and returns the real status."""
        with tempfile.TemporaryDirectory() as directory:
            package = Path(directory) / "disvm-runtime"
            package.mkdir()
            script = package / "run-dis64-pilot.sh"
            script.write_text('#!/bin/sh\n[ "$#" -eq 0 ] || exit 99\nexit 17\n')
            args = menu.argparse.Namespace(out=directory, no_install=False,
                                          launch="pilot", document="ignored Я;$(false).b")
            with contextlib.redirect_stdout(io.StringIO()):
                status = menu.show_products(args, "/bin/bash", False)
            if status != 17:
                self.fail("codec launcher changed argv or concealed its failure")


    def test_token_query_example_is_a_portable_menu_entry(self):
        """Entry 17 launches the real source-built example without a GUI/document prompt."""
        with tempfile.TemporaryDirectory() as directory:
            package = Path(directory) / "disvm-runtime"
            package.mkdir()
            (package / "run-token-query.sh").write_text("#!/bin/sh\nexit 0\n")
            entries = menu.product_entries(Path(directory))
            if "17" not in entries or entries["17"][0] != "tokens" or entries["17"][3]:
                self.fail("token-query example missing or incorrectly treated as graphical")


    def test_syntax_service_is_discoverable_without_graphics(self):
        """Menu 16 exposes the portable service check without a document prompt."""
        with tempfile.TemporaryDirectory() as directory:
            package = Path(directory) / "disvm-runtime"
            package.mkdir()
            script = package / "run-syntax-check.sh"
            script.write_text("#!/bin/sh\nexit 0\n")
            entries = menu.product_entries(Path(directory))
            if "16" not in entries or entries["16"][0] != "syntax" or entries["16"][3]:
                self.fail("portable syntax service check is missing or classified as graphical")


    def test_storage_demo_discovery_from_host_package(self):
        """The standalone codec demo is visible even without an IDE runtime."""
        with tempfile.TemporaryDirectory() as directory:
            package = Path(directory) / "disvm-host"
            package.mkdir()
            script = package / "run-dis64-storage.sh"
            script.write_text("#!/bin/sh\nexit 0\n")
            entries = menu.product_entries(Path(directory))
            if "15" not in entries or entries["15"][0] != "storage" or entries["15"][3]:
                self.fail("semantic Dis64 demo missing or mislabeled graphical")

    def test_storage_launch_preserves_tool_status_without_document(self):
        """A codec demo has no editor/font arguments and returns the real status."""
        with tempfile.TemporaryDirectory() as directory:
            package = Path(directory) / "disvm-runtime"
            package.mkdir()
            script = package / "run-dis64-storage.sh"
            script.write_text('#!/bin/sh\n[ "$#" -eq 0 ] || exit 99\nexit 17\n')
            args = menu.argparse.Namespace(out=directory, no_install=False,
                                          launch="storage", document="ignored Я;$(false).b")
            with contextlib.redirect_stdout(io.StringIO()):
                status = menu.show_products(args, "/bin/bash", False)
            if status != 17:
                self.fail("codec launcher changed argv or concealed its failure")


    def test_flashvm_native_module_discovery_and_status(self):
        """Discover the real installed extension runner; no source/font arguments leak in."""
        with tempfile.TemporaryDirectory() as directory:
            package = Path(directory) / "disvm-runtime"
            package.mkdir()
            script = package / "run-flashvm-native-module.sh"
            script.write_text('#!/bin/sh\n[ "$#" -eq 0 ] || exit 99\nexit 17\n')
            entries = menu.product_entries(Path(directory))
            if "18" not in entries or entries["18"][0] != "flashvm-native" or entries["18"][3]:
                self.fail("native module example missing or marked graphical")
            args = menu.argparse.Namespace(out=directory, no_install=False,
                                          launch="flashvm-native", document="ignored source.b")
            with contextlib.redirect_stdout(io.StringIO()):
                status = menu.show_products(args, "/bin/bash", False)
            if status != 17:
                self.fail("native module launcher concealed the real status or changed argv")


if __name__ == "__main__":
    unittest.main()
