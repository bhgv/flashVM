/* Copyright (c) 2026 bhgv
 * EN: Keep copied MP4 headers with each progressive source, independent of GC.
 * RU: Хранить копию заголовков MP4 у порционного источника независимо от GC.
 */
#ifndef FVM_MP4_METADATA_HPP
#define FVM_MP4_METADATA_HPP /* MP4 source metadata / Метаданные источника MP4. */
#include "../../details/string.hpp"
#include "../../details/vector.hpp"


/* EN: Own signed box matrices and the selected video track's opaque XML strings.
 * RU: Владеть матрицами заголовков со знаком и строками XML видеодорожки. */
struct FVM_MP4Metadata
{
    fvm_detail::vector<double> movie;                 /* mvhd 3x3 matrix / Матрица mvhd 3x3. */
    fvm_detail::vector<double> track;                 /* tkhd 3x3 matrix / Матрица tkhd 3x3. */
    fvm_detail::vector<fvm_detail::string> spherical;  /* UUID payloads / Содержимое блоков UUID. */


    /* EN: Exchange ownership with other without allocation or callbacks.
     * RU: Обменяться данными с other без выделения памяти и обратных вызовов. */
    void swap(FVM_MP4Metadata &other)
    {
        movie.swap(other.movie);
        track.swap(other.track);
        spherical.swap(other.spherical);
    }


    /* EN: Report whether the current profile has any supplemental fields.
     * RU: Есть ли дополнительные поля для текущего профиля. */
    bool empty() const
    {
        return movie.empty() && track.empty() && spherical.empty();
    }
};

#endif
