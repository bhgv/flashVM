# Copyright (c) 2026 bhgv
# EN: Assemble the source grammar fragments into one Coco/R input in the build tree.
# RU: Соединить фрагменты грамматики в один вход Coco/R в дереве сборки.
set(grammar "")
foreach(part IN LISTS GRAMMAR_PARTS)
  file(READ "${GRAMMAR_SOURCE}/${part}" contents)
  string(APPEND grammar "${contents}
")
endforeach()
file(WRITE "${GRAMMAR_OUTPUT}" "${grammar}")
