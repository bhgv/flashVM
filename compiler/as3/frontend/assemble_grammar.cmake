# Copyright (c) 2026 bhgv
# EN: Concatenate the ordered source grammar fragments into Coco/R input.
# RU: Соединить упорядоченные части грамматики в исходник для Coco/R.
set(grammar "")
foreach(fragment IN LISTS PARTS)
  file(READ "${fragment}" contents)
  string(APPEND grammar "${contents}")
endforeach()
file(WRITE "${OUTPUT}" "${grammar}")
