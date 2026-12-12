# Copyright (c) 2026 bhgv
# EN: Adapt the bundled AGG scanline coverage at build time for C++98 signed arithmetic.
# RU: Адаптировать покрытие строк AGG при сборке к знаковой арифметике C++98.


# EN: Rewrite the exact text old in header, failing if the pinned implementation changed.
# RU: Заменить точный фрагмент old в header, проверив соответствие закреплённой версии.
function(fvm_agg_replace variable old new)
    string(FIND "${${variable}}" "${old}" offset)
    if(offset EQUAL -1)
        message(FATAL_ERROR "The pinned AGG coverage implementation changed: ${old}")
    endif()
    string(REPLACE "${old}" "${new}" result "${${variable}}")
    set(${variable} "${result}" PARENT_SCOPE)
endfunction()


# EN: Generate compatible headers for target from upstream in this build's output.
# RU: Создать для target совместимые заголовки upstream в каталоге этой сборки.
function(fvm_agg_coverage target upstream)
    set(output "${CMAKE_CURRENT_BINARY_DIR}/agg-coverage")
    foreach(name agg_rasterizer_scanline_aa.h agg_rasterizer_scanline_aa_nogamma.h agg_rasterizer_cells_aa.h)
        set(source "${upstream}/${name}")
        file(READ "${source}" header)
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${source}")
        if(name STREQUAL "agg_rasterizer_cells_aa.h")
            fvm_agg_replace(header "(x1 - (ex << poly_subpixel_shift)) << 1"
                                   "(x1 - ex * poly_subpixel_scale) * 2")
        else()
            # EN: AGG uses the same eight fractional bits for coordinates and alpha.
            # Split the quotient before subtracting the area, preserving floor rounding
            # for either orientation and avoiding a scaled signed intermediate.
            # RU: В AGG восемь дробных бит и у координат, и у альфы. Вычитаем
            # округлённую вверх площадь, чтобы сохранить округление обеих ориентаций.
            fvm_agg_replace(header "int cover = area >> (poly_subpixel_shift*2 + 1 - aa_shift);"
                "return coverage_alpha(area >> (poly_subpixel_shift*2 + 1 - aa_shift));\n        }\n\n        AGG_INLINE unsigned coverage_alpha(int cover) const\n        {")
            fvm_agg_replace(header "calculate_alpha((cover << (poly_subpixel_shift + 1)) - area)"
                "coverage_alpha(cover - area / (2 * poly_subpixel_scale) - (area % (2 * poly_subpixel_scale) > 0))")
            fvm_agg_replace(header "calculate_alpha(cover << (poly_subpixel_shift + 1))" "coverage_alpha(cover)")
        endif()
        file(GENERATE OUTPUT "${output}/${name}" CONTENT "${header}")
    endforeach()
    target_include_directories(${target} BEFORE PUBLIC "${output}")
endfunction()
