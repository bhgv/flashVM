/* Copyright (c) 2026 bhgv
 * EN: Place left and right HTML image floats and reserve the occupied line width.
 * RU: Размещать изображения HTML у краёв и резервировать занятую ширину строки.
 */


/* EN: The available horizontal text area and first bottom edge of an active float.
 * RU: Доступная область строки и ближайний нижний край активного изображения. */
struct TextImageLimits
{
    double left;   /* Text may start here. */
    double right;  /* Text may extend to this coordinate. */
    double bottom; /* Earliest bottom edge, or the current row if there is no float. */
};


/* EN: Place images in document order, retaining the positions in the layout.
 * RU: Размещать изображения в порядке разметки с сохранением позиций в раскладке. */
class TextImageFlow
{
    fvm_detail::vector<FVM_TextLayoutImage> &images_; /* Owned and retained by the layout. */
    double width_;  /* Text area width before floats. */
    size_t first_;  /* Earliest placed image that may still overlap a row. */
    size_t next_;   /* First image awaiting placement. */
    double bottom_; /* Lowest edge including clearance. */


    /* EN: Bound a row at top using already placed images. */
    /* RU: Ограничить строку на top по уже размещённым изображениям. */
    FVM_Result limits(double top, TextImageLimits &out, size_t &budget)
    {
        out.left = 0;
        out.right = width_;
        out.bottom = top;
        for (size_t i = first_; i < next_; ++i)
        {
            if (!budget)
            {
                return FVM_UNSUPPORTED;
            }
            --budget;
            const FVM_TextLayoutImage &image = images_[i];
            const double bottom = image.y + image.height + image.vspace;
            if (bottom <= top)
            {
                if (i == first_)
                {
                    ++first_;
                }
                continue;
            }
            if (image.right)
            {
                const double edge = image.x - image.hspace;
                out.right = out.right < edge ? out.right : edge;
            }
            else
            {
                const double edge = image.x + image.width + image.hspace;
                out.left = out.left > edge ? out.left : edge;
            }
            out.bottom = out.bottom == top || bottom < out.bottom ? bottom : out.bottom;
        }
        return FVM_OK;
    }

public:


    /* EN: Initialize the flow over images sorted by source byte.
     * RU: Подготовить размещение изображений, упорядоченных по байтам текста. */
    TextImageFlow(fvm_detail::vector<FVM_TextLayoutImage> &images, double width)
        : images_(images), width_(width), first_(0), next_(0), bottom_(0)
    {
    }


    /* EN: Place images from earlier text before laying out the row at top.
     * RU: Разместить изображения из предшествующего текста до раскладки строки на top. */
    FVM_Result line(size_t byte, double &top, TextImageLimits &out, size_t &budget)
    {
        FVM_Result result = limits(top, out, budget);
        while (result == FVM_OK && next_ < images_.size() && (images_[next_].byte < byte || !images_[next_].byte))
        {
            FVM_TextLayoutImage &image = images_[next_];
            if (out.bottom > top && out.right - out.left < image.width + 2 * image.hspace)
            {
                top = out.bottom;
            }
            else
            {
                image.x = image.right ? out.right - image.width - image.hspace : out.left + image.hspace;
                image.y = top + image.vspace;
                const double bottom = image.y + image.height + image.vspace;
                bottom_ = bottom_ > bottom ? bottom_ : bottom;
                ++next_;
            }
            result = limits(top, out, budget);
        }
        while (result == FVM_OK && out.right <= out.left && out.bottom > top)
        {
            top = out.bottom;
            result = limits(top, out, budget);
        }
        return result;
    }


    /* EN: Place floats after the last text row and include their height in the layout.
     * RU: Разместить изображения после последней строки и учесть их высоту. */
    FVM_Result finish(size_t size, double top, double &height, size_t &budget)
    {
        TextImageLimits area;
        const FVM_Result result = line(size, top, area, budget);
        height = height > bottom_ ? height : bottom_;
        return result;
    }
};
