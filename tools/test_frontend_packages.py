#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Check frontend selection and installed executables / Проверить выбор и установку фронтенда."""

import sys
import os
from pathlib import Path
import subprocess
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[1]  # Real packaging scripts under test.


class FrontendTests(unittest.TestCase):
    """Tool doubles inspect selection only; real SDL movie acceptance is a separate test."""

    # EN: Run project and options with an optional simulated compiler failure. Return process and argv logs.
    # RU: Вызвать project с options и, при необходимости, имитацией ошибки компилятора. Вернуть процесс и журнал аргументов.
    def probe_builder(self, options, project="vm", build_failure="", sdl3_sdk="", media=False):
        with tempfile.TemporaryDirectory(prefix="GUI selection ") as directory:
            root = Path(directory)
            (root / "flashVM").mkdir()
            (root / "flashVM/DEFS.txt").write_text("GRAPHICS_AGG\nHEADLESS\n" +
                                                  ("MEDIA\n" if media else "NO_MEDIA\n"))
            if media:
                upstream = root / "external/ffmpeg/upstream"
                upstream.mkdir(parents=True)
                (upstream / "configure").write_text("#!/bin/sh\n")

            (root / "flashVM/cmake/profiles").mkdir(parents=True)
            (root / "flashVM/cmake/profiles/minimal.defs").write_text("NO_GRAPHICS\nHEADLESS\n")
            (root / "clutter sdk").mkdir()
            (root / "clutter sdk/clutter3d-source.json").write_text("{}")
            (root / "tools/sdl2").mkdir(parents=True)
            (root / "tools/workspace").mkdir()
            (root / "tools/workspace/build-selected.sh").write_bytes(
                (ROOT / "tools/workspace/build-selected.sh").read_bytes()
            )
            (root / "build-workspace.sh").write_bytes((ROOT / "build-workspace.sh").read_bytes())
            log = root / "calls"
            cmake = root / "cmake"
            cmake.write_text(
                '#!/bin/sh\nif [ "$1" = "--version" ]; then echo "cmake version 3.10.2"; exit 0; fi\n'
                'printf "%s\\n" "$@" >> "$PROBE_LOG"\n'
                'if [ "$2" = "-DSDL_WAYLAND=OFF" ]; then touch .wayland-disabled; exit 0; fi\n'
                'if [ "$1" = "--build" ] && [ -n "$PROBE_BUILD_FAILURE" ]; then\n'
                '    case "$2" in */vm|*/vm-*) ;; *) exit 0 ;; esac\n'
                '    if [ "$PROBE_BUILD_FAILURE" = "unrelated" ]; then echo "other build error" >&2; exit 9; fi\n'
                '    if [ -f "$2/.wayland-disabled" ] && [ "$PROBE_BUILD_FAILURE" = "wayland" ]; then exit 0; fi\n'
                '    echo "wayland-generated-protocols/wayland-client-protocol.h: error: WAYLAND_wl_proxy_marshal_flags" >&2\n'
                '    exit 9\n'
                'fi\n'
            )
            cmake.chmod(0o755)
            (root / "tools/sdl2/ensure_sdk.py").write_text(
                'import os\nfrom pathlib import Path\np=Path(os.environ["PROBE_LOG"])\n'
                'p.write_text(p.read_text()+"SDK_BOOTSTRAP\\n" if p.exists() else "SDK_BOOTSTRAP\\n")\n'
                'print("/private SDL SDK/lib/cmake/SDL2")\n'
            )
            sdk_builder = root / "flashVM/external/clutter3d/build_managed.py"
            sdk_builder.parent.mkdir(parents=True)
            sdk_builder.write_text(
                'import os, sys\nfrom pathlib import Path\n'
                'with open(os.environ["PROBE_LOG"], "a") as log:\n'
                '    log.write("CLUTTER_BOOTSTRAP " + sys.argv[sys.argv.index("--renderer") + 1] + "\\n")\n'
                'print(Path("clutter sdk").resolve())\n'
            )
            (root / "tools/build-paired-sdk.sh").write_bytes((ROOT / "tools/build-paired-sdk.sh").read_bytes())
            if project == "desktop-ide":
                # Dependency selection is exercised with an explicit host SDK stub;
                # real generator/AVM1 execution has separate compiler/runtime checks.
                sdk = root / "tools/coco-r-C"
                sdk.mkdir()
                (sdk / "select-sdk.sh").write_text(
                    'select_cocor_sdk() { COCOR_ROOT="$1/sdk"; '
                    'COCOR_EXECUTABLE="$2/cocor/cocor"; need_cocor=1; }\n'
                )
            environment = dict(
                os.environ, CMAKE=str(cmake), PROBE_LOG=str(log), PROBE_BUILD_FAILURE=build_failure,
                SDL2_DIR="", SDL3_DIR=sdl3_sdk, FVM_CLUTTER3D_SDK="",
            )
            result = subprocess.run(
                [
                    "bash",
                    str(root / "build-workspace.sh"),
                    "--projects",
                    project,
                    "--no-install",
                    "--build-root",
                    str(root / "output"),
                    *options,
                ],
                env=environment,
                cwd=root,
                capture_output=True,
                text=True,
            )
            return result, log.read_text() if log.exists() else ""

    def test_default_graphical_build_uses_player_and_audio(self):
        """Normal menu/root VM selection builds the in-tree SDL2 and enables the player."""
        result, log = self.probe_builder([])
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertNotIn("SDK_BOOTSTRAP", log)
        self.assertIn("-DFVM_BUILD_DESKTOP_FRONTEND=ON", log)
        self.assertIn("-DFVM_ENABLE_SDL_AUDIO=ON", log)
        self.assertIn("-DSDL2_DIR=\n", log)


    # EN: Preserve the selected build parallelism when compiling FFmpeg.
    # RU: Сохранять выбранное число задач при компиляции FFmpeg.
    def test_media_uses_selected_job_count(self):
        result, log = self.probe_builder(["--jobs", "1"], media=True)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("-DFVM_FFMPEG_JOBS=1", log)
        result, log = self.probe_builder(["--jobs", "1"], media=False)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertNotIn("-DFVM_FFMPEG_JOBS=", log)


    # EN: Retry the bundled SDL compile once after the generated Wayland error.
    # RU: Проверить один повтор сборки встроенной SDL после ошибки сгенерированного Wayland.
    def test_bundled_sdl_retries_wayland_protocol_failure(self):
        result, log = self.probe_builder([], build_failure="wayland")
        self.assertEqual(result.returncode, 0, result.stderr)
        vm_build = f"--build\n{result.args[result.args.index('--build-root') + 1]}/vm\n"
        self.assertEqual(log.count(vm_build), 2)
        self.assertEqual(log.count("-DSDL_WAYLAND=OFF\n"), 1)


    # EN: Preserve unrelated build failures and a failed Wayland retry.
    # RU: Передать постороннюю ошибку сборки и ошибку повторной сборки Wayland.
    def test_wayland_retry_does_not_hide_build_failures(self):
        for failure, attempts in (("unrelated", 1), ("still-fails", 2)):
            with self.subTest(failure=failure):
                result, log = self.probe_builder([], build_failure=failure)
                self.assertEqual(result.returncode, 9)
                vm_build = f"--build\n{result.args[result.args.index('--build-root') + 1]}/vm\n"
                self.assertEqual(log.count(vm_build), attempts)
                self.assertEqual(log.count("-DSDL_WAYLAND=OFF\n"), attempts - 1)

    def test_explicit_console_build_never_bootstraps_sdl(self):
        """Offline/no-player builds retain SDK-independent console behavior."""
        result, log = self.probe_builder(["--no-player"])
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertNotIn("SDK_BOOTSTRAP", log)
        self.assertIn("-DFVM_BUILD_DESKTOP_FRONTEND=OFF", log)
        self.assertIn("-DFVM_ENABLE_SDL_AUDIO=OFF", log)

    def test_minimal_profile_never_bootstraps_sdl(self):
        """A no-graphics profile must never be silently presented as a GUI binary."""
        result, log = self.probe_builder(["--vm-profiles", "minimal"])
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertNotIn("SDK_BOOTSTRAP", log)

    def test_explicit_frontends_select_separate_build_dirs_and_flags(self):
        """Clutter and fb enable their own demo and require no SDL target."""
        cases = (
            ("clutter3d", ["--clutter-sdk", "clutter sdk"], "ON", "OFF"),
            ("sdl3-gpu", [], "OFF", "OFF"),
            ("fb", [], "OFF", "ON"),
            ("none", [], "OFF", "OFF"),
        )
        for frontend, options, clutter, framebuffer in cases:
            with self.subTest(frontend=frontend):
                result, log = self.probe_builder(["--frontend", frontend, *options])
                self.assertEqual(result.returncode, 0, result.stderr)
                self.assertIn("-DFVM_BUILD_DESKTOP_FRONTEND=OFF", log)
                self.assertIn("-DFVM_ENABLE_SDL_AUDIO=OFF", log)
                self.assertIn("-DFVM_BUILD_EXAMPLES=OFF", log)
                self.assertIn("-DFVM_EXAMPLE_SDL3_GPU=" + ("ON" if frontend == "sdl3-gpu" else "OFF"), log)
                self.assertIn("-DSDL3_DIR=\n", log)
                self.assertIn(f"-DFVM_EXAMPLE_CLUTTER3D={clutter}", log)
                self.assertIn(f"-DFVM_EXAMPLE_LINUX_FB={framebuffer}", log)
                if frontend != "none":
                    self.assertIn(f"/output/vm-{frontend}\n", log)

    # EN: Pass an explicitly selected SDL3 SDK through to CMake 3.10.
    # RU: Передать явно выбранный SDK SDL3 в CMake 3.10.
    def test_sdl3_can_use_installed_sdk(self):
        result, log = self.probe_builder(["--frontend", "sdl3-gpu"], sdl3_sdk="/installed/SDL3/lib/cmake/SDL3")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("-DSDL3_DIR=/installed/SDL3/lib/cmake/SDL3", log)

    # EN: Check that the selected renderer reaches the bootstrap and its independent build directory.
    # RU: Проверить передачу рендерера сборщику SDK и выбор отдельного каталога сборки.
    def test_managed_clutter_uses_separate_renderer_build(self):
        result, log = self.probe_builder(["--frontend", "clutter3d", "--clutter-renderer", "gles2"])
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("CLUTTER_BOOTSTRAP gles2\n", log)
        self.assertIn("/output/vm-clutter3d-gles2\n", log)
        self.assertIn("clutter sdk\n", log)

    def test_clutter_requires_sdk_before_configuring(self):
        """An explicit Clutter build cannot silently fall back to another SDK."""
        result, log = self.probe_builder(["--frontend", "clutter3d", "--clutter-sdk", "absent"])
        self.assertEqual(result.returncode, 2, result.stderr)
        self.assertIn("no provenance marker", result.stderr)
        self.assertEqual(log, "")

    @unittest.skipUnless(sys.platform.startswith("linux") and sys.maxsize > 2**32, "DesktopIDE packaging uses Linux64")
    def test_desktop_assets_use_ordinary_vm_builds(self):
        """Check that DesktopIDE builds the ordinary engines with either frontend setting."""
        legacy, log = self.probe_builder([], "disvm-editor")
        self.assertEqual(legacy.returncode, 2, legacy.stderr)
        self.assertIn("Unknown project: disvm-editor", legacy.stderr)
        self.assertEqual(log, "")
        for options in ([], ["--no-player"], ["--frontend", "sdl3-gpu", "--vm-profiles", "player"]):
            result, log = self.probe_builder(options, "desktop-ide")
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertNotIn("DVM_RUNTIME_EDITOR", log)
            self.assertNotIn("paired-flashvm", log)
            self.assertIn("/output/vm\n", log)
            self.assertIn("/output/disvm-runtime\n", log)
            self.assertIn("-DFVM_ENABLE_STYXRPC=ON", log)
            self.assertIn("-DDVM_DESKTOP_BYTECODE=ON", log)
            self.assertIn("/paired-native", log)
            self.assertIn("-DFVM_BUILD_DESKTOP_FRONTEND=" + ("OFF" if "--no-player" in options else "ON"), log)
            if "sdl3-gpu" in options:
                self.assertIn("/output/vm-player-sdl3-gpu\n", log)
                self.assertIn("-DFVM_EXAMPLE_SDL3_GPU=ON\n", log)
            for option in ("-DDVM_AS_VIEW_COMPILER=", "-DDVM_FIR_COMPILER=",
                           "-DDVM_FIR_OPTIMIZER=", "-DDVM_SWF_LINKER=", "compiler/as2"):
                self.assertIn(option, log)
            self.assertNotIn("SDK_BOOTSTRAP", log)

    # EN: Run the complete relocated Dis64 documentation regression with this interpreter.
    # RU: Проверить все ссылки отдельного SDK Dis64 тем же интерпретатором Python.
    def test_dis64_sdk_guides(self):
        result = subprocess.run(
            [sys.executable, str(ROOT / "tools/install/tests/test_dis64_guides.py")],
            capture_output=True,
            text=True,
        )
        if result.returncode:
            self.fail("Dis64 SDK guide regression: " + result.stderr)


    # EN: Run the FIR installer against placeholder build products and verify its guide links.
    # RU: Вызвать установщик FIR с заглушками продуктов сборки и проверить ссылки руководств.
    def test_fir_sdk_guides_use_source_grammar(self):
        with tempfile.TemporaryDirectory(prefix="FIR SDK guides ") as temporary:
            root = Path(temporary)
            build = root / "build" / "fir"
            build.mkdir(parents=True)
            programs = ("fir1", "fir1_source", "fir1_opt", "fir1_table_run",
                        "fir1_integer_identities_example", "fir1_dis_example")
            for name in programs:
                (build / name).write_bytes(b"FIR installer test product\n")
            out = root / "relocated SDK"
            result = subprocess.run(
                ["bash", ROOT / "tools/install-workspace.sh", "--projects", "fir",
                 "--build-root", build.parent, "--out", out],
                capture_output=True,
                text=True,
                env=dict(os.environ, PYTHON=sys.executable),
            )
            self.assertEqual(result.returncode, 0, result.stderr)

            sdk = out / "fir"
            public = "https://github.com/bhgv/flashVM/"
            grammar = "/master/fir/v1/compiler/source-grammar"
            for guide, target in (("COVERAGE", "tree" + grammar),
                                  ("INT_BITS", "blob" + grammar + "/scalar.atg"),
                                  ("SOURCE_ALIASES", "blob" + grammar + "/limbo.atg")):
                for suffix in (".md", ".ru.md"):
                    with self.subTest(guide=guide + suffix):
                        contents = (sdk / "docs" / (guide + suffix)).read_text(encoding="utf-8")
                        self.assertIn("](" + public + target + ")", contents)
            self.assertIn("](../include/fir.h)", (sdk / "docs/COVERAGE.md").read_text(encoding="utf-8"))
            self.assertTrue((sdk / "include/fir.h").is_file())
            self.assertTrue((sdk / "PACKAGE.txt").is_file())


    def test_limbo_alias_guides_use_shipped_headers(self):
        """A relocated alias SDK guide must use its include directory and public omitted sources."""
        with tempfile.TemporaryDirectory(prefix="Alias guide links ") as temporary:
            package = Path(temporary)
            (package / "include").mkdir()
            (package / "include/resolve.h").write_bytes((ROOT / "compiler/limbo/frontend/resolve.h").read_bytes())
            guide = package / "ALIASES.md"
            guide.write_bytes((ROOT / "compiler/limbo/frontend/ALIASES.md").read_bytes())
            result = subprocess.run([sys.executable, str(ROOT / "tools/link-installed-limbo-docs.py"),
                                     str(ROOT), str(package)], capture_output=True, text=True)
            if result.returncode or "](include/resolve.h)" not in guide.read_text():
                self.fail("alias guide lost its shipped C API header: " + result.stderr)
            if "https://github.com/bhgv/flashVM/blob/master/compiler/limbo/frontend/resolve.c" not in guide.read_text():
                self.fail("omitted resolver implementation did not use its public source")

    def test_console_docs_omit_optional_graphical_guides(self):
        """A console package rewrites only installed documents and falls back to public source links."""
        with tempfile.TemporaryDirectory(prefix="Console guide links ") as temporary:
            package = Path(temporary)
            guide = package / "NATIVE_MODULES.md"
            guide.write_bytes((ROOT / "disVM/runtime/NATIVE_MODULES.md").read_bytes())
            result = subprocess.run([os.environ.get("PYTHON", "python3"),
                                     str(ROOT / "tools/link-installed-runtime-docs.py"),
                                     str(ROOT), str(package)], capture_output=True, text=True)
            if result.returncode or (package / "docs/as2/VIEW.md").exists():
                self.fail("console guide linking required or synthesized an absent GUI guide: " + result.stderr)
            if "https://github.com/bhgv/flashVM/blob/master/compiler/limbo/frontend/NATIVE_C.md" not in guide.read_text():
                self.fail("omitted native compiler guide was not linked to its public source")

    def test_installer_selects_actual_graphical_executable(self):
        """The generic flashvm command must copy the player, keeping a separate console command."""
        for graphical in (False, True):
            with self.subTest(graphical=graphical), tempfile.TemporaryDirectory() as directory:
                root = Path(directory)
                build = root / "build/vm"
                build.mkdir(parents=True)
                profile = ROOT / "flashVM/cmake/profiles/player-jit.defs"
                (build / "CMakeCache.txt").write_text(
                    "FVM_DEFS_FILE:FILEPATH="
                    + str(profile)
                    + "\nFVM_BUILD_DESKTOP_FRONTEND:BOOL="
                    + ("ON" if graphical else "OFF")
                    + "\n"
                )
                for name, text in (
                    ("flashvm_reference_swf", "CONSOLE"),
                    ("flashvm_player", "WINDOW"),
                ):
                    (build / name).write_text("#!/bin/sh\nprintf '%s\\n' '" + text + "'\n")
                out = root / "out"
                result = subprocess.run(
                    [
                        "bash",
                        str(ROOT / "tools/install-workspace.sh"),
                        "--projects",
                        "vm",
                        "--build-root",
                        str(root / "build"),
                        "--out",
                        str(out),
                    ],
                    capture_output=True,
                    text=True,
                )
                self.assertEqual(result.returncode, 0, result.stderr)
                package = out / "flashvm" / ("agg-sdl2-jit-no-fonts" if graphical else "agg-headless-jit-no-fonts")
                actual = subprocess.check_output([str(package / "flashvm")], text=True).strip()
                console = subprocess.check_output(
                    [str(package / "flashvm-console")], text=True
                ).strip()
                self.assertEqual(actual, "WINDOW" if graphical else "CONSOLE")
                self.assertEqual(console, "CONSOLE")
                if graphical:
                    self.assertTrue((out / "flashvm/run-demo.sh").is_file())
                    self.assertTrue((package / "run-demo.sh").is_file())


    # EN: Install two otherwise identical SDL/JIT profiles and verify the shared paired player.
    # RU: Установить два SDL/JIT-профиля с разной поддержкой шрифтов и проверить общий плеер.
    def test_fontless_profile_keeps_installed_font_player(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            for name, profile in (("text", "text-jit"), ("graphics", "player-jit")):
                build = root / "build" / name
                build.mkdir(parents=True)
                definitions = ROOT / f"flashVM/cmake/profiles/{profile}.defs"
                (build / "CMakeCache.txt").write_text(
                    f"FVM_DEFS_FILE:FILEPATH={definitions}\n"
                    "FVM_BUILD_DESKTOP_FRONTEND:BOOL=ON\nFVM_ENABLE_STYXRPC:BOOL=ON\n"
                )
                for program in ("flashvm_reference_swf", "flashvm_player", "flashvm_styx_player"):
                    (build / program).write_text(f"#!/bin/sh\nprintf '%s\\n' '{name}'\n")
                result = subprocess.run(
                    ["bash", ROOT / "tools/install-workspace.sh", "--projects", "vm",
                     "--build-root", root / "build", "--vm-build", build, "--out", root / "out"],
                    capture_output=True, text=True,
                )
                self.assertEqual(result.returncode, 0, result.stderr)
            vm = root / "out/flashvm"
            self.assertEqual(subprocess.check_output([vm / "flashvm_styx_player"], text=True), "text\n")
            self.assertEqual(subprocess.check_output(
                [vm / "agg-sdl2-jit-no-fonts/flashvm_styx_player"], text=True), "graphics\n")


if __name__ == "__main__":
    unittest.main()
