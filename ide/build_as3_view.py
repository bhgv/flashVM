# Copyright (c) 2026 bhgv
"""Build the DesktopIDE SWF 9 with the native DisVM compiler service.
Собрать DesktopIDE SWF 9 штатным сервисом компиляции DisVM.
"""
import argparse
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory


# EN: Compile staged AS3 and scene snapshots, then publish only a successful movie.
# RU: Собрать снимки AS3 и сцены, затем опубликовать только успешно собранный фильм.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("--disvm", type=Path, required=True,
                        help="DisVM executable built with DVM_RUNTIME_COMPILER enabled")
    parser.add_argument("--no-jit", action="store_true", help="Run the build module in the DisVM interpreter")
    args = parser.parse_args()
    output = args.output.resolve()
    runtime = args.disvm.resolve()
    compiler = runtime.with_name("desktop-as3-build.dis")
    if not compiler.is_file():
        parser.error(f"missing compiler companion: {compiler}")
    sources = Path(__file__).resolve().with_name("as3")
    with TemporaryDirectory(prefix="desktop-as3-", dir=output.parent) as temp:
        work = Path(temp)
        for name in ("DesktopView.as3", "DesktopView.swlp", "ToolbarButton.as3",
                     "DesktopPane.as3", "WorkspaceDialog.as3", "WorkspaceSources.as3",
                     "PaneGesture.as3", "WorkspaceLayout.as3", "DesktopMenu.as3", "DesktopWelcome.as3",
                     "DesktopTutorial.as3", "TutorialAssets.as3", "TutorialPicture.as3", "WorkspaceSource.as3", "SourceExchange.as3", "WorkspaceConfirm.as3", "DesktopCommands.as3",
                     "WorkspaceTerminal.as3", "WorkspaceMovie.as3", "MovieInspector.as3", "MovieSource.as3",
                     "MovieWatch.as3", "MovieDebugData.as3", "WorkspaceGroup.as3", "AttachedSources.as3",
                     "MovieTasks.as3", "AttachedInspector.as3", "WorkspaceVectors.as3", "WorkspaceVector.as3",
                     "VectorDrawing.as3", "VectorInk.as3", "ShelfPreviews.as3", "VectorTools.as3", "VectorTimeline.as3",
                     "DisWatch.as3", "DisWatchData.as3", "VectorEditPreview.as3",
                     "RightShelf.as3", "ShelfMenuSpec.as3", "ShelfActions.as3", "WorkspaceFrame.as3", "SceneObjectMenu.as3", "VectorRasters.as3", "WorkspaceCrashReport.as3", "CrashSource.as3", "InspectorShelf.as3", "WatchValueFormat.as3", "VectorGuides.as3", "VectorGeometry.as3", "VectorBoolean.as3", "WatchPaths.as3", "SourceCondition.as3", "SourceSymbols.as3", "SourceNavigation.as3", "WheelPreview.as3", "ShapePicker.as3", "WatchFormula.as3", "WatchGraph.as3", "ProjectSearch.as3"):
            shutil.copyfile(sources / name, work / name)
        shutil.copytree(sources / "shelf", work / "shelf")
        mode = "--no-jit" if args.no_jit else "--jit"
        subprocess.run((runtime, "--native-spawn", mode, compiler), cwd=work, check=True)
        (work / "desktop-view.swf").replace(output)


if __name__ == "__main__":
    main()
