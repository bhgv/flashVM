# Copyright (c) 2026 bhgv
"""Build the DesktopIDE SWF 9 with the native DisVM compiler service.
Собрать DesktopIDE SWF 9 штатным сервисом компиляции DisVM.
"""
import argparse
import json
from pathlib import Path
import re
import shutil
import subprocess
import xml.etree.ElementTree as ET
from tempfile import TemporaryDirectory

from build_tutorials import SVG, path_commands


# EN: Read editable drawing-tool outlines in the skin's twelve-unit grid.
# RU: Прочитать контуры инструментов в двенадцатиединичной сетке оформления.
def tool_glyphs(path):
    root = ET.parse(path).getroot()
    if root.tag != SVG + "svg" or root.get("viewBox") != "0 0 12 12":
        raise ValueError(f"invalid tool icon grid: {path}")
    icons = {}
    for group in root.findall(SVG + "g"):
        identifier = group.attrib["id"]
        if not identifier.startswith("tool-"):
            raise ValueError(f"invalid tool icon ID: {identifier}")
        key = identifier[5:]
        if not key.isdecimal() or key in icons:
            raise ValueError(f"invalid or duplicate tool code: {key}")
        lines = []
        for element in group.findall(SVG + "path"):
            tokens = path_commands(element.attrib["d"], 12).split(",")
            start = None
            for index in range(0, len(tokens), 3):
                verb, x, y = tokens[index:index + 3]
                if verb == "0":
                    start = (x, y)
                    lines.append([x, y])
                elif verb == "1" and start is not None:
                    lines[-1].extend((x, y))
                elif verb == "4" and start is not None:
                    lines[-1].extend(start)
                else:
                    raise ValueError(f"tool {key} requires explicit line segments")
        if not lines or any(len(line) < 4 for line in lines):
            raise ValueError(f"empty tool contour: {key}")
        icons[key] = "|".join(",".join(line) for line in lines)
    return icons


# EN: Pack the same original monogram as AS2 into the temporary AS3 project.
# RU: Упаковать исходный вензель AS2 во временный проект AS3.
def desktop_skin(path, source):
    svg = ET.parse(path).getroot()
    paths = [path_commands(item.attrib["d"], 1190) for item in svg.findall(SVG + "path")]
    if not paths or svg.get("viewBox") != "0 0 1190 370":
        raise ValueError(f"invalid welcome artwork: {path}")
    data = ",".join(paths)
    chunks = [data[i:i + 180] for i in range(0, len(data), 180)]
    toolbar = path.parent.parent / "as2" / "desktop-paired-svg-toolbar-icons.as"
    icons = dict(re.findall(r'desktopSVGToolIcons\[(\d+)\] = "([0-9,|]+)";', toolbar.read_text(encoding="utf-8")))
    icons.update(tool_glyphs(path.with_name("vector-tools.svg")))
    commands = sorted(map(int, icons))
    glyphs = "".join(f'if (key == {key}) {{ return "{icons[str(key)]}"; }}' for key in commands)
    # EN: Keep the generated glyphs with their skin within the existing snapshot budget.
    # RU: Поместить значки в класс оформления в пределах существующего бюджета снимков.
    skin = source.rsplit("}", 2)[0]
    return (skin + "public static function points():String {"
        + 'return "' + '" + "'.join(chunks) + '"; }'
        + 'public static function glyph(key:Number):String {' + glyphs + 'return ""; } } }')


# EN: Augment the staged skin with the original vector artwork.
# RU: Дополнить подготовленное оформление исходной векторной графикой.
def desktop_art(path, output):
    source = output.read_text(encoding="utf-8")
    output.write_text(desktop_skin(path, source), encoding="utf-8")


# EN: Embed original OBJ text in small AS3 tokens. Runtime imports use the same parser.
# RU: Встроить исходные OBJ короткими литералами AS3. Импорт использует тот же разбор.
def viewer_models(sources, output, embed, rig=False):
    code = ["// Copyright (c) 2026 bhgv", "package desktop { public final class ViewerModels {"]
    for name in ("boat", "beacon"):
        text = (sources / "models" / name / (name + ".obj")).read_text(encoding="utf-8") if embed else ""
        tokens = [json.dumps(text[i:i + 80], ensure_ascii=False) for i in range(0, len(text), 80)] or ['""']
        code.append("public static function " + name + "():String { return " + " + ".join(tokens) + "; }")
    # EN: The real SMD is copied only into the dedicated test movie, never the IDE.
    # RU: SMD встраивается только в тестовый фильм, а не в IDE.
    if rig:
        text = (sources / "models/woman/woman.smd").read_text(encoding="utf-8")
        chunks = []
        for i, start in enumerate(range(0, len(text), 4800)):
            name = "rigPart" + str(i)
            chunks.append("ViewerModels." + name + "()")
            code.append("public static function " + name + "():String { return " +
                        " + ".join(json.dumps(text[j:min(j+80,start+4800)])
                                   for j in range(start,min(len(text),start+4800),80)) + "; }")
        code.append("public static function woman():String { return " + " + ".join(chunks) + "; }")
    output.write_text("\n".join(code + ["} }"]), encoding="utf-8")


# EN: Compile staged AS3 and scene snapshots, then publish only a successful movie.
# RU: Собрать снимки AS3 и сцены, затем опубликовать только успешно собранный фильм.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("--disvm", type=Path, required=True,
                        help="DisVM executable built with DVM_RUNTIME_COMPILER enabled")
    parser.add_argument("--viewer", action="store_true", help="Build just the 3D viewer as a standalone SWF 9")
    parser.add_argument("--embed-viewer-fixtures", action="store_true", help=argparse.SUPPRESS)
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
        viewer_models(sources, work / "ViewerModels.as3", args.viewer or args.embed_viewer_fixtures, args.embed_viewer_fixtures)
        for name in ("Viewer3D.as3", "WorkspaceFiles.as3", "WorkspaceFileJob.as3", "WorkspaceFileWatch.as3", "WorkspaceFileReply.as3", "WorkspaceDirectory.as3", "FileDialog.as3", "FileRowView.as3", "FileScroll.as3", "FileTable.as3", "Mesh3D.as3", "RigMesh3D.as3", "SmdRig3D.as3", "RigPose3D.as3", "RigSpline3D.as3", "BvhMotion3D.as3", "AmcMotion3D.as3", "Md5Motion3D.as3", "IqeMotion3D.as3", "XMotion3D.as3", "ViewerMotion3D.as3", "ViewerLayout3D.as3", "Polygon3D.as3", "AsciiStl3D.as3", "MeshProjection.as3", "MeshViewRenderer.as3",
                     "DesktopView.as3", "DesktopView.swlp", "ToolbarButton.as3",
                     "DesktopPane.as3", "WorkspaceDialog.as3", "WorkspaceSources.as3", "SourceDiagnostic.as3",
                     "SourceDiagnosticBalloon.as3",
                     "PaneGesture.as3", "WorkspaceLayout.as3", "AuxiliaryWindow.as3", "DesktopMenu.as3", "DesktopWelcome.as3",
                     "DesktopTutorial.as3", "TutorialAssets.as3", "TutorialPicture.as3", "HelpReaderLayout.as3", "HelpArticle.as3", "HelpMarkdown.as3", "HelpSearch.as3", "HelpExampleActions.as3", "WorkspaceSource.as3", "SourceExchange.as3", "WorkspaceConfirm.as3", "DesktopCommands.as3",
                     "WorkspaceTerminal.as3", "WorkspaceMovie.as3", "MovieControls.as3", "MovieInspector.as3", "MovieBreakpoints.as3", "MovieBreakpointList.as3", "MovieSourceWatches.as3", "MovieSource.as3",
                     "MovieWatch.as3", "MovieDebugData.as3", "WorkspaceGroup.as3", "AttachedSources.as3",
                     "MovieTasks.as3", "AttachedInspector.as3", "WorkspaceVectors.as3", "WorkspaceVector.as3", "VectorTransfer.as3",
                     "VectorDrawing.as3", "VectorInk.as3", "BrushOutline.as3", "BrushSamples.as3", "BrushDraft.as3", "BrushHistory.as3", "BrushTransform.as3", "BrushPath.as3", "BrushFitQueue.as3", "BrushProtection.as3", "TimelineBrush.as3", "BrushNodes.as3", "BrushNodeCommands.as3", "BrushSurface.as3",
                     "ShelfPreviews.as3", "VectorTools.as3", "VectorTimeline.as3",
                     "DisWatch.as3", "DisWatchData.as3", "DisEditorDebug.as3", "VectorEditPreview.as3",
                     "RightShelf.as3", "ShelfMenuSpec.as3", "ShelfActions.as3", "WorkspaceFrame.as3", "SceneObjectMenu.as3", "VectorRasters.as3", "VectorScope.as3", "WorkspaceCrashReport.as3", "CrashSource.as3", "InspectorShelf.as3", "InspectorHelp.as3", "WatchValueFormat.as3", "VectorGuides.as3", "VectorGuideControls.as3", "VectorGeometry.as3", "VectorBoolean.as3", "WatchPaths.as3", "SourceCondition.as3", "SourceSymbols.as3", "SourceNavigation.as3", "SourceNavigationIndex.as3", "SourceEditorKeys.as3", "SourceTabHistory.as3", "SourceTabMenu.as3", "SourceTabCloseBatch.as3", "ProjectShelf.as3", "ProjectResultRows.as3", "ProjectShelfScan.as3", "SourceGutter.as3", "SourceDebugBar.as3", "SourceLineMarks.as3", "SourceEditHistory.as3", "SourceBreakpoints.as3", "SourceDivider.as3", "SourceChoices.as3", "SourceCompletion.as3", "SourceCatalog.as3", "SourceReferenceMenu.as3", "SourceEditMenu.as3", "MovieLaunch.as3", "MovieEditorDebug.as3", "MovieWatchTabs.as3", "MovieWatchCanvas.as3", "MovieWatchCard.as3", "MovieWatchHistory.as3", "MovieWatchViewport.as3", "WatchDragLayers.as3", "MovieWatchTools.as3", "SourceTextDrag.as3", "WheelPreview.as3", "ShapePicker.as3", "WatchFormula.as3", "WatchGraph.as3", "ProjectSearch.as3", "DesktopAtlas.as3", "DesktopSkin.as3", "ScenePalette.as3", "ScenePaletteDrawing.as3", "VectorPath.as3", "VectorTransform.as3"):
            shutil.copyfile(sources / name, work / name)
        if args.viewer:
            shutil.copyfile(sources / "viewer/DesktopView.as3", work / "DesktopView.as3")
        desktop_art(sources.parent / "assets/fvm-welcome.svg", work / "DesktopSkin.as3")
        shutil.copytree(sources / "shelf", work / "shelf")
        mode = "--no-jit" if args.no_jit else "--jit"
        subprocess.run((runtime, "--native-spawn", mode, compiler), cwd=work, check=True)
        (work / "desktop-view.swf").replace(output)


if __name__ == "__main__":
    main()
