/* Copyright (c) 2027 bhgv
 * EN: Split a glTF CUBICSPLINE segment at another path's key time.
 * RU: Разделить участок CUBICSPLINE glTF в ключе соседнего канала.
 */


/* EN: Save a finite float without overflowing the destination.
 * RU: Записать конечное число без переполнения при переходе к float. */
static int curve_float(float *dst, double value)
{
    if (!(value >= -FLT_MAX && value <= FLT_MAX)) {
        return 0;
    }
    *dst = (float)value;
    return 1;
}


/* EN: Read both derivatives even at unused endpoints. For an inserted
 * key, preserve the derivative of the raw four-component polynomial.
 * Only the published rotation is normalized. Constant extensions have
 * zero tangents on the held side. See glTF 2.0, appendix C.5.
 * RU: Проверить обе производные даже на неиспользуемых концах.
 * Во вставленном ключе сохранить производную исходного полинома,
 * нормировать только выдаваемый поворот. Со стороны удерживаемой
 * позы касательная равна нулю. См. glTF 2.0, приложение C.5. */
static int motion_curve(const GltfSpan *samples, size_t key, size_t lanes,
    float *dst, modelio_gltf_curve *curve, double t, double start, double next)
{
    const size_t row = 3*key;
    const int more = row+3 < samples->count;
    float *in = lanes == 4 ? curve->incoming.rotation : curve->incoming.translation;
    float *out = lanes == 4 ? curve->outgoing.rotation : curve->outgoing.translation;
    float first[4], last[4], end[4];
    double value[4], norm = 0;
    size_t i;
    if (!motion_key(samples,row+1,lanes,dst) ||
        !read_floats(samples->bytes+row*samples->stride,first,lanes) ||
        !read_floats(samples->bytes+(row+2)*samples->stride,last,lanes)) {
        return 0;
    }
    if (t <= start || !more) {
        if (t == start && key) {
            memcpy(in,first,lanes*sizeof(float));
        }
        if (t == start && more) {
            memcpy(out,last,lanes*sizeof(float));
        }
        return 1;
    }
    if (!motion_key(samples,row+4,lanes,end) ||
        !read_floats(samples->bytes+(row+3)*samples->stride,first,lanes)) {
        return 0;
    }
    for (i = 0; i < lanes; ++i) {
        const double dt = next-start;
        const double u = (t-start)/dt;
        const double delta = (double)end[i]-dst[i];
        const double b = dt*last[i];
        const double c = 3*delta-2*b-dt*first[i];
        const double d = b+dt*first[i]-2*delta;
        const double derivative = (b+u*(2*c+3*u*d))/dt;
        value[i] = dst[i]+u*(b+u*(c+u*d));
        if (!curve_float(in+i,derivative)) {
            return 0;
        }
        out[i] = in[i];
        norm += value[i]*value[i];
    }
    norm = lanes == 4 ? sqrt(norm) : 1;
    if (lanes == 4 && (!curve_float(&curve->magnitude,norm) || !(curve->magnitude > 0))) {
        return 0;
    }
    for (i = 0; i < lanes; ++i) {
        if (!curve_float(dst+i,value[i]/norm)) {
            return 0;
        }
    }
    return 1;
}
