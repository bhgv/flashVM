# Copyright (c) 2026 bhgv
# EN: Build the native runtime's interchangeable Dis modules and IDE lexers.
# RU: Сборка нативных модулей Dis и лексеров IDE.

# Native-cell IDE modules live beside their matching runner, never in the legacy package.
set(DVM_COCOR_LIMBO_ROOT "${root}/tools/coco-r-limbo" CACHE PATH "Explicit Coco/R Limbo generator source")
if(NOT EXISTS "${DVM_COCOR_LIMBO_ROOT}/CMakeLists.txt")
  message(FATAL_ERROR "Provide DVM_COCOR_LIMBO_ROOT containing the source-built generator")
endif()
add_subdirectory("${DVM_COCOR_LIMBO_ROOT}" ide-cocor)
file(GLOB syntax_frames "${DVM_COCOR_LIMBO_ROOT}/upstream/frames/*.frm")
set(syntax_products)
foreach(profile limbo as)
  set(grammar "${root}/ide/syntax/${profile}lex.atg")
  set(generated "${CMAKE_CURRENT_BINARY_DIR}/syntax/${profile}lex.b")
  set(binary "${CMAKE_CURRENT_BINARY_DIR}/${profile}lex.dis")
  add_custom_command(OUTPUT "${generated}"
    COMMAND "${PYTHON_EXECUTABLE}" "${root}/ide/syntax/generate.py"
      --generator "$<TARGET_FILE:cocor>" --frames "${DVM_COCOR_LIMBO_ROOT}/upstream/frames"
      --grammar "${grammar}" --output "${generated}"
    DEPENDS cocor "${grammar}" "${root}/ide/syntax/generate.py" ${syntax_frames} VERBATIM)
  add_custom_command(OUTPUT "${binary}"
    COMMAND "$<TARGET_FILE:limbo_dis>" -I "${u}/module" -o "${binary}" "${generated}"
    DEPENDS limbo_dis "${generated}" "${u}/module/sys.m" "${u}/module/draw.m" VERBATIM)
  list(APPEND syntax_products "${binary}")
endforeach()
set(includes -I "${u}/module" -I "${root}/ide/dis" -I "${root}/ide/dis/bridge"
  -I "${root}/ide/syntax"
  -I "${root}/ide/dis/examples/workspace" -I "${root}/disVM/module" -I "${root}/disVM/broker")
set(module_names ideatlas idedeskclip idecore ideworkspace idecompiler idebuildpanel ideartifact idedeskpane idedesktop workspace-example ide-console console-check uibridge ideinput idebridge idecomplete idebuiltins editor-console idefiles bufio string arg readdir debug dis styx styxservers libraries-check ideviewport idefileops idesearch decimal-append ideclipboard idefield field-demo brokerdiag ideprojection projection-check ideinspect idevalue idedocprojection regex regex-check idebrowser)
set(module_sources "${root}/ide/dis/bridge/ideatlas.b" "${root}/ide/dis/bridge/idedeskclip.b" "${root}/ide/dis/idecore.b" "${root}/ide/dis/bridge/ideworkspace.b"
  "${root}/ide/dis/bridge/idecompiler.b" "${root}/ide/dis/bridge/idebuildpanel.b" "${root}/ide/dis/bridge/ideartifact.b" "${root}/ide/dis/bridge/idedeskpane.b" "${root}/ide/dis/bridge/idedesktop.b"
  "${root}/ide/dis/examples/workspace/main.b" "${root}/ide/dis/examples/native-console/main.b"
  "${root}/disVM/examples/console-check/main.b" "${root}/disVM/limbo/uibridge.b"
  "${root}/ide/dis/bridge/ideinput.b" "${root}/ide/dis/bridge/idebridge.b"
  "${root}/ide/dis/bridge/idecomplete.b" "${root}/ide/dis/bridge/idebuiltins.b"
  "${root}/ide/dis/examples/editor-console/main.b"
  "${root}/ide/dis/bridge/idefiles.b"
  "${view}/libraries/bufio.b" "${view}/libraries/string.b" "${view}/libraries/arg.b"
  "${view}/libraries/readdir.b" "${view}/libraries/debug.b" "${view}/libraries/dis.b"
  "${view}/libraries/styx.b" "${view}/libraries/styxservers.b"
  "${root}/disVM/examples/standard-modules/main.b"
  "${root}/ide/dis/bridge/ideviewport.b"
  "${root}/ide/dis/bridge/idefileops.b" "${root}/ide/dis/bridge/idesearch.b"
  "${root}/disVM/examples/decimal-append/main.b" "${root}/ide/dis/bridge/ideclipboard.b" "${root}/ide/dis/bridge/idefield.b"
  "${root}/ide/dis/examples/graphical-editor/field-demo.b" "${root}/disVM/broker/brokerdiag.b" "${root}/ide/dis/bridge/ideprojection.b"
  "${root}/ide/dis/examples/projection/main.b" "${root}/ide/dis/bridge/ideinspect.b" "${root}/ide/dis/bridge/idevalue.b" "${root}/ide/dis/bridge/idedocprojection.b"
  "${view}/libraries/regex.b" "${u}/appl/lib/tests/regex-unicode.b" "${root}/ide/dis/bridge/idebrowser.b")
list(APPEND module_names ideterminal)
list(APPEND module_sources "${root}/ide/dis/bridge/ideterminal.b")
file(GLOB module_headers "${root}/ide/dis/*.m" "${root}/ide/dis/bridge/*.m"
  "${root}/ide/dis/examples/workspace/*.m" "${root}/disVM/module/*.m" "${root}/disVM/broker/*.m" "${u}/module/*.m")
list(APPEND module_headers "${root}/disVM/limbo/scalarowner_loaded.b"
  "${root}/ide/dis/bridge/ideterminal-reload.b"
  "${root}/ide/dis/bridge/idedebug_local_reload.b"
  "${root}/disVM/limbo/styxvalue_graph_read.b" "${root}/disVM/limbo/styxvalue_graph_write.b"
  "${root}/disVM/limbo/styxvalue_table_access.b"
  "${root}/disVM/limbo/styxmodref_value.b" "${root}/disVM/limbo/styxfield_scalars.b"
  "${root}/disVM/limbo/styxnamed_port.b" "${root}/disVM/limbo/styxnamed_record.b" "${root}/disVM/limbo/styxnamed_carrier.b" "${root}/disVM/limbo/styxnamed_scalar.b" "${root}/disVM/limbo/styxnamed_cell_val.b"
  "${root}/disVM/limbo/styxnamed_cell_path.b" "${root}/disVM/limbo/styxnamed_path_wire.b"
  "${root}/disVM/limbo/styxnamed_structured.b"
  "${root}/disVM/limbo/styxnamed_projection.b" "${root}/disVM/limbo/styxnamed_table.b"
  "${root}/disVM/limbo/styxnamed_table_access.b"
  "${root}/disVM/limbo/styxfield_groups.b" "${root}/disVM/limbo/styxfield_rows.b"
  "${root}/disVM/limbo/styxfield_arrays.b"
  "${root}/disVM/limbo/styxfield_projection.b" "${root}/disVM/limbo/styxfield_record_arrays.b")
list(APPEND module_headers "${root}/disVM/limbo/scalarowner_pool.b")
list(APPEND module_headers "${root}/ide/dis/bridge/idedebug_flash.b"
  "${root}/ide/dis/bridge/idedebug_dis.b" "${root}/ide/dis/bridge/idedebug_profile.b"
  "${root}/ide/dis/bridge/idedebug_dis_tasks.b" "${root}/ide/dis/bridge/idedebug_dis_stack.b"
  "${root}/ide/dis/bridge/idedebug_dis_catalog.b"
  "${root}/ide/dis/bridge/idedebug_dis_condition.b"
  "${root}/ide/dis/bridge/idedebug_dis_display.b" "${root}/ide/dis/bridge/idedebug_dis_points.b"
  "${root}/ide/dis/bridge/idedebug_transport.b"
  "${root}/ide/dis/bridge/idedebug_rebuild.b"
  "${root}/ide/dis/bridge/idedebug_rebuild_sources.b"
  "${root}/ide/dis/bridge/idedebug_flash_project.b"
  "${root}/ide/dis/bridge/idedebug_sources.b"
  "${root}/ide/dis/bridge/idedebug_symbols.b")
list(APPEND module_headers "${root}/ide/dis/bridge/idedeskpane-text.b"
  "${root}/ide/dis/bridge/idedeskpane-vector.b"
  "${root}/ide/dis/bridge/idedeskpane-paint.b"
  "${root}/ide/dis/bridge/idedeskpane-scene.b"
  "${root}/ide/dis/bridge/idedeskpane-framesource.b"
  "${root}/ide/dis/bridge/idedeskpane-onion.b"
  "${root}/ide/dis/bridge/idedeskpane-object.b"
  "${root}/ide/dis/bridge/idedeskpane-layers.b"
  "${root}/ide/dis/bridge/idedeskpane-keys.b"
  "${root}/ide/dis/bridge/idedeskpane-sourcekeys.b"
  "${root}/ide/dis/bridge/idedeskpane-sceneart.b"
  "${root}/ide/dis/bridge/idedeskpane-layerstructure.b"
  "${root}/ide/dis/bridge/idedeskpane-build.b"
  "${root}/ide/dis/bridge/idedeskpane-ink.b"
  "${root}/ide/dis/bridge/idedeskpane-diagnostic.b"
  "${root}/ide/dis/bridge/idevectorcoverage.b"
  "${root}/ide/dis/bridge/idevectorfile.b"
  "${root}/ide/dis/bridge/idevectorappearance.b"
  "${root}/ide/dis/bridge/idevectorgeometry.b"
  "${root}/ide/dis/bridge/idevectorstyles.b"
  "${root}/ide/dis/bridge/idevectorimportmath.b"
  "${root}/ide/dis/bridge/idevectorimportpath.b"
  "${root}/ide/dis/bridge/idevectorimportarc.b"
  "${root}/ide/dis/bridge/idevectorimportfigures.b"
  "${root}/ide/dis/bridge/idevectorimport.b"
  "${root}/ide/dis/bridge/idevectorids.b"
  "${root}/ide/dis/bridge/idevectorxml.b"
  "${root}/ide/dis/bridge/idevectorscrub.b"
  "${root}/ide/dis/bridge/idevectorscenemasks.b"
  "${root}/ide/dis/bridge/idevectorbound.b"
  "${root}/ide/dis/bridge/idevectorscrubassets.b"
  "${root}/ide/dis/bridge/idevectorraster.b"
  "${root}/ide/dis/bridge/idevectorclipscript.b"
  "${root}/ide/dis/bridge/idevectorclipnest.b"
  "${root}/ide/dis/bridge/idevectorlibrary.b"
  "${root}/ide/dis/bridge/idevectorlibrarysample.b"
  "${root}/ide/dis/bridge/idevectortiming.b"
  "${root}/ide/dis/bridge/idedeskpane-library.b"
  "${root}/ide/dis/bridge/idedeskpane-library-removal.b"
  "${root}/ide/dis/bridge/idedeskpane-library-update.b"
  "${root}/ide/dis/bridge/idevectortweenpreview.b"
  "${root}/ide/dis/bridge/idevectortweenresample.b"
  "${root}/ide/dis/bridge/idevectorswlexport.b"
  "${root}/ide/dis/bridge/idevectorswlshape.b"
  "${root}/ide/dis/bridge/idevectorscene.b"
  "${root}/ide/dis/bridge/idevectorscenepaths.b"
  "${root}/ide/dis/bridge/idevectorsceneactions.b"
  "${root}/ide/dis/bridge/idevectorscenetimeline.b"
  "${root}/ide/dis/tests/idevectorids_checks.b"
  "${root}/ide/dis/tests/idevectorscene_checks.b"
  "${root}/ide/dis/bridge/idevectorbrushgeometry.b"
  "${root}/ide/dis/bridge/idevectormergedrawing.b"
  "${root}/ide/dis/bridge/idevectorsavedbrush.b"
  "${root}/ide/dis/bridge/idevectorpainttopology.b"
  "${root}/ide/dis/bridge/idevectorcutcurve.b"
  "${root}/ide/dis/bridge/idevectorcutintersections.b"
  "${root}/ide/dis/bridge/idevectorcutcontacts.b"
  "${root}/ide/dis/bridge/idevectorcutcoincidence.b"
  "${root}/ide/dis/bridge/idevectorcutsupport.b"
  "${root}/ide/dis/bridge/idevectorcutwinding.b"
  "${root}/ide/dis/bridge/idevectorcutspans.b"
  "${root}/ide/dis/bridge/idevectorcutboundary.b"
  "${root}/ide/dis/bridge/idevectorcutindex.b"
  "${root}/ide/dis/bridge/idevectorcutgraph.b"
  "${root}/ide/dis/bridge/idevectorcutoutline.b"
  "${root}/ide/dis/bridge/idevectorbrushsweep.b"
  "${root}/ide/dis/bridge/idevectorbrushunion.b")
list(APPEND module_headers "${root}/ide/dis/tests/idevectoredit_checks.b" "${root}/ide/dis/tests/idevectornodes_checks.b" "${root}/ide/dis/tests/idevectorclip_checks.b" "${root}/ide/dis/tests/idevectorfit_checks.b" "${root}/ide/dis/bridge/idevectorwire.b" "${root}/ide/dis/bridge/idevectorpresentation.b" "${root}/ide/dis/bridge/idevectorchain.b" "${root}/ide/dis/bridge/idevectoredit.b" "${root}/ide/dis/bridge/idevectorbrushfit.b" "${root}/ide/dis/bridge/idevectorpick.b" "${root}/ide/dis/bridge/idevectorcancel.b" "${root}/ide/dis/bridge/idevectorlocal.b" "${root}/ide/dis/bridge/idevectornodes.b" "${root}/ide/dis/bridge/idevectornodecurve.b" "${root}/ide/dis/bridge/idevectornodebreak.b" "${root}/ide/dis/bridge/idevectoroverlaycache.b" "${root}/ide/dis/bridge/idevectorclipboard.b" "${root}/ide/dis/bridge/ideinkacquire.b" "${root}/ide/dis/bridge/ideinkfit.b" "${root}/ide/dis/bridge/idevectorviewport.b" "${root}/ide/dis/bridge/idedesktopatlas.b" "${root}/ide/dis/bridge/idedesktopshelf.b"
    "${root}/ide/dis/bridge/idedesktopgeometry.b" "${root}/ide/dis/bridge/idedesktoptools.b")
list(APPEND module_names capture-demo asincviews ideinkworker idemdi iderails idetools idetoolpalette iderecent idepick idethumbnails idetabview idedocking idesourcedomain idedebug vector-demo idevector idesyntax idetokenquery syntax-check tokenquery-demo)
list(APPEND module_sources "${root}/disVM/examples/asincviews/main.b" "${root}/disVM/limbo/asincviews.b" "${root}/ide/dis/bridge/ideinkworker.b" "${root}/ide/dis/bridge/idemdi.b" "${root}/ide/dis/bridge/iderails.b" "${root}/ide/dis/bridge/idetools.b" "${root}/ide/dis/bridge/idetoolpalette.b" "${root}/ide/dis/bridge/iderecent.b" "${root}/ide/dis/bridge/idepick.b" "${root}/ide/dis/bridge/idethumbnails.b" "${root}/ide/dis/bridge/idetabview.b" "${root}/ide/dis/bridge/idedocking.b" "${root}/ide/dis/bridge/idesourcedomain.b" "${root}/ide/dis/bridge/idedebug.b" "${root}/ide/dis/examples/vector/main.b" "${root}/ide/dis/bridge/idevector.b" "${root}/ide/dis/bridge/idesyntax.b" "${root}/ide/dis/bridge/idetokenquery.b" "${root}/ide/dis/examples/syntax/main.b" "${root}/ide/dis/examples/token-query/main.b")
# Portable cooperative task ownership is a library and separately runnable example.
list(APPEND module_names idevectorlabels idebulk bulkports-test asinctasks tasks-demo)
list(APPEND module_sources
  "${root}/ide/dis/bridge/idevectorlabels.b"
  "${root}/ide/dis/bridge/idebulk.b"
  "${root}/ide/dis/tests/idebulk_test.b"
  "${root}/disVM/limbo/asinctasks.b"
  "${root}/disVM/examples/asinctasks/main.b")
list(APPEND module_names providerwatch)
list(APPEND module_sources "${root}/disVM/limbo/providerwatch.b")
list(APPEND module_names proxyowner)
list(APPEND module_sources "${root}/disVM/limbo/proxyowner.b")
# EN/RU: Ship the matched typed network libraries with the ordinary native build.
# Поставлять matching typed network libraries в обычной native-сборке.
foreach(network_module styxintref styxchannel styxvalue styxnamed styxmodref styxexec styxupload styxnodes styxfield proxyref proxyframe proxystream proxynetio proxynet proxyroute proxyregistry proxyserver)
 list(APPEND module_names ${network_module})
 list(APPEND module_sources "${root}/disVM/limbo/${network_module}.b")
endforeach()
file(GLOB syntax_headers "${root}/ide/syntax/*.m")
list(APPEND module_headers ${syntax_headers})
include("${CMAKE_CURRENT_LIST_DIR}/Vfsctl.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/LaunchContext.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/UnibusSources.cmake")
list(LENGTH module_names module_count)
math(EXPR module_last "${module_count}-1")
set(products)
foreach(index RANGE ${module_last})
 list(GET module_names ${index} name)
 list(GET module_sources ${index} source)
 add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/${name}.dis" "${CMAKE_CURRENT_BINARY_DIR}/${name}.sbl"
  COMMAND "$<TARGET_FILE:limbo_dis>" -g ${includes} -o "${CMAKE_CURRENT_BINARY_DIR}/${name}.dis" "${source}"
  DEPENDS limbo_dis "${source}" ${module_headers} VERBATIM)
 list(APPEND products "${CMAKE_CURRENT_BINARY_DIR}/${name}.dis" "${CMAKE_CURRENT_BINARY_DIR}/${name}.sbl")
endforeach()
add_custom_target(disvm_native_modules ALL DEPENDS ${products} ${syntax_products})
