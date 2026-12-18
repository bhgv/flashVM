/* Copyright (c) 2026 bhgv
 * EN: Measure HTML image boxes from the retained symbol or loaded content.
 * RU: Измерять прямоугольники изображений HTML по символу или результату загрузки.
 */

namespace
{


/* EN: Read a numeric descriptor field, defaulting to zero when absent.
 * RU: Прочитать числовое поле записи либо вернуть ноль при его отсутствии. */
double image_extent(const FVM_Object &image, const char *key)
{
    const fvm_movieclip_storage::Properties::const_iterator value = image.properties.find(key);
    return value != image.properties.end() && value->second.type == FVM_VALUE_NUMBER ? value->second.number : 0;
}
}


/* EN/RU: See text_html.hpp. / См. text_html.hpp. */
void fvm_text_html_layout_images(FVM_Object *state, fvm_detail::vector<FVM_TextLayoutImage> &images)
{
    using namespace fvm_movieclip_storage;
    FVM_Object *table = 0;
    if (!state || private_object(state, FVM_TEXT_HTML_IMAGES, table) != FVM_OK)
    {
        return;
    }
    for (Slots::const_iterator i = table->indexed.begin(); i != table->indexed.end(); ++i)
    {
        FVM_Object &image = *i->second.object;
        FVM_Object *content = 0;
        if (private_object(&image, FVM_TEXT_HTML_IMAGE_OBJECT, content) != FVM_OK || !content)
        {
            continue;
        }
        double width = image_extent(image, FVM_TEXT_HTML_IMAGE_WIDTH);
        double height = image_extent(image, FVM_TEXT_HTML_IMAGE_HEIGHT);
        FVM_Object *info = 0;
        double natural_width = image_extent(image, FVM_TEXT_HTML_IMAGE_INTRINSIC_WIDTH);
        double natural_height = image_extent(image, FVM_TEXT_HTML_IMAGE_INTRINSIC_HEIGHT);
        if (private_object(&image, FVM_TEXT_HTML_IMAGE_INFO, info) == FVM_OK && info)
        {
            const FVM_Value w = fvm_avm2::load_slot(info, fvm_avm2::InfoWidth);
            const FVM_Value h = fvm_avm2::load_slot(info, fvm_avm2::InfoHeight);
            natural_width = w.type == FVM_VALUE_NUMBER ? w.number : 0;
            natural_height = h.type == FVM_VALUE_NUMBER ? h.number : 0;
        }
        width = width > 0 ? width : natural_width;
        height = height > 0 ? height : natural_height;
        if (!(width > 0 && width <= 1000000 && height > 0 && height <= 1000000))
        {
            continue;
        }
        FVM_Value align;
        const bool right = field(&image, FVM_TEXT_HTML_IMAGE_RIGHT, align) == FVM_OK &&
            align.type == FVM_VALUE_BOOLEAN && align.boolean;
        const FVM_TextLayoutImage box = {i->first, width, height,
            image_extent(image, FVM_TEXT_HTML_IMAGE_HSPACE), image_extent(image, FVM_TEXT_HTML_IMAGE_VSPACE), right, 0, 0};
        images.push_back(box);
    }
}
