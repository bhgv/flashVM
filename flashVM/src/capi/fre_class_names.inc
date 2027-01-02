/* Copyright (c) 2027 bhgv
 * EN: Resolve only built-in class names before opening a construction scope.
 * RU: До начала создания разрешать только имена встроенных классов.
 */
enum ClassKind { PlainObject, ErrorObject, Date, TypedVector, Vector3D, Matrix3D, Array, ByteArray, BitmapData, Point, Rectangle, Matrix, ColorTransform }; /* Trusted builtin identities / Встроенные типы. */


/* EN: Match an exact bounded UTF-8 class name; never resolve guest classes.
 * RU: Сопоставить точное ограниченное имя UTF-8 без поиска классов гостя. */
FREResult select_class(const uint8_t *name, ClassKind &kind, fvm_avm2::Type &elementVector,
    fvm_avm2::GlobalNative &errorClass)
{
    size_t length = 0;
    while (length <= FVM_FRE_NAME_LIMIT && name[length])
    {
        ++length;
    }
    const char *bytes = reinterpret_cast<const char *>(name);
    if (!length || length > FVM_FRE_NAME_LIMIT || fvm_utf8_validate(bytes, length, 0) != FVM_UTF8_OK)
    {
        return FRE_INVALID_ARGUMENT;
    }
    if (!std::strcmp(bytes, "Array"))
    {
        kind = Array;
    }
    else if (!std::strcmp(bytes,"Matrix3D") || !std::strcmp(bytes,"flash.geom.Matrix3D") ||
        !std::strcmp(bytes,"flash.geom::Matrix3D"))
    {
        kind = Matrix3D;
    }
    else if (!std::strcmp(bytes,"Vector3D") || !std::strcmp(bytes,"flash.geom.Vector3D") ||
        !std::strcmp(bytes,"flash.geom::Vector3D"))
    {
        kind = Vector3D;
    }
    else if (!std::strcmp(bytes, "Date"))
    {
        kind = Date;
    }
    else if (!std::strcmp(bytes, "Object"))
    {
        kind = PlainObject;
    }
    else if (!std::strcmp(bytes,"Point") || !std::strcmp(bytes,"flash.geom.Point") ||
        !std::strcmp(bytes,"flash.geom::Point"))
    {
        kind = Point;
    }
    else if (!std::strcmp(bytes,"Matrix") || !std::strcmp(bytes,"flash.geom.Matrix") ||
        !std::strcmp(bytes,"flash.geom::Matrix"))
    {
        kind = Matrix;
    }
    else if (!std::strcmp(bytes,"ColorTransform") || !std::strcmp(bytes,"flash.geom.ColorTransform") ||
        !std::strcmp(bytes,"flash.geom::ColorTransform"))
    {
        kind = ColorTransform;
    }
    else if (!std::strcmp(bytes,"Rectangle") || !std::strcmp(bytes,"flash.geom.Rectangle") ||
        !std::strcmp(bytes,"flash.geom::Rectangle"))
    {
        kind = Rectangle;
    }
    else if (!std::strcmp(bytes, "flash.utils.ByteArray") || !std::strcmp(bytes, "flash.utils::ByteArray") ||
        !std::strcmp(bytes, "ByteArray"))
    {
        kind = ByteArray;
    }
    else if (!std::strcmp(bytes, "flash.display.BitmapData") ||
        !std::strcmp(bytes, "flash.display::BitmapData") || !std::strcmp(bytes, "BitmapData"))
    {
        kind = BitmapData;
    }
    else if ((errorClass = fvm_fre::named_error(bytes,length)) != fvm_avm2::NoNative)
    {
        kind = ErrorObject;
    }
    else if ((elementVector = fre_vector_kind(bytes)) != fvm_avm2::AnyType)
    {
        kind = TypedVector;
    }
    else
    {
        return FRE_NO_SUCH_NAME;
    }
    return FRE_OK;
}
