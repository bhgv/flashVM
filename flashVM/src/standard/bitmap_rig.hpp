/* Copyright (c) 2027 bhgv
 * EN: Parent-first rigid transforms and analytic one/two-link targets.
 * RU: Преобразования от корня к потомкам и решение для одного или двух звеньев.
 */
#ifndef FVM_BITMAP_RIG_HPP
#define FVM_BITMAP_RIG_HPP
#include <algorithm>
#include <cmath>

namespace fvm_rig
{


struct Point
{
    double v[3]; /* Cartesian coordinates / Декартовы координаты. */
};


struct Matrix
{
    double m[9]; /* Local or world rotation by rows / Поворот по строкам. */
};


struct Joint
{
    int parent;      /* Earlier joint or -1 / Предыдущий сустав или -1. */
    Point offset;    /* Sample translation / Локальный перенос. */
    Point bind;      /* Rest pivot / Исходный центр. */
    Matrix inverse;  /* Inverse bind rotation / Обратный исходный поворот. */
    Matrix local;    /* Local rotation with edits / Поворот с правками. */
    Point origin;    /* World pivot / Мировой центр. */
    Matrix world;    /* World rotation / Мировой поворот. */
    bool edited;     /* Return local override / Вернуть поправку. */
};


/* EN: Compose row-major rotations a and b without aliasing either input.
 * RU: Вычислить произведение поворотов a и b в отдельной матрице. */
inline Matrix product(const Matrix &a, const Matrix &b)
{
    Matrix c;
    for (unsigned int i = 0; i < 9; i += 3)
    {
        for (unsigned int j = 0; j < 3; ++j)
        {
            c.m[i+j] = a.m[i]*b.m[j] + a.m[i+1]*b.m[j+3] + a.m[i+2]*b.m[j+6];
        }
    }
    return c;
}


/* EN: Compose a wheel edit about Z then Y with the supplied local rotation.
 * RU: Применить пользовательские углы Z и Y к локальному повороту сустава. */
inline void rotate(Joint &joint, double z, double y)
{
    const double cz = std::cos(z);
    const double sz = std::sin(z);
    const double cy = std::cos(y);
    const double sy = std::sin(y);
    const Matrix delta = {{cz*cy,-sz,cz*sy, sz*cy,cz,sz*sy, -sy,0,cy}};
    joint.local = product(joint.local, delta);
}


/* EN: Interpolate unit quaternion samples a and b along the short arc at fraction u.
 * Reject malformed samples before normalizing the blended rotation into out.
 * RU: Смешать единичные кватернионы a и b по короткой дуге с долей u.
 * Отбросить неверные отсчёты до нормализации результата в out. */
inline bool interpolate(Matrix &out, const double *a, const double *b, double u)
{
    double cosine = 0;
    double aa = 0;
    double bb = 0;
    for (unsigned int i = 0; i < 4; ++i)
    {
        cosine += a[i]*b[i];
        aa += a[i]*a[i];
        bb += b[i]*b[i];
    }
    if (!(std::fabs(aa-1) <= 1e-5 && std::fabs(bb-1) <= 1e-5))
    {
        return false;
    }
    const double sign = cosine < 0 ? -1 : 1;
    cosine = std::min(1.0,std::fabs(cosine));
    double left = 1-u;
    double right = u;
    if (cosine < 0.9995)
    {
        const double angle = std::acos(cosine);
        const double divisor = std::sin(angle);
        left = std::sin(angle*(1-u))/divisor;
        right = std::sin(angle*u)/divisor;
    }
    right *= sign;
    const double x = a[0]*left+b[0]*right;
    const double y = a[1]*left+b[1]*right;
    const double z = a[2]*left+b[2]*right;
    const double w = a[3]*left+b[3]*right;
    const double n = 2/(x*x+y*y+z*z+w*w);
    const Matrix result = {{1-n*(y*y+z*z),n*(x*y-z*w),n*(x*z+y*w),
                             n*(x*y+z*w),1-n*(x*x+z*z),n*(y*z-x*w),
                             n*(x*z-y*w),n*(y*z+x*w),1-n*(x*x+y*y)}};
    out = result;
    return true;
}


/* EN: Refresh world space from first through count, skipping the unchanged prefix.
 * RU: Обновить мировые координаты от first до count без неизменного начала. */
inline void forward(Joint *joints, size_t count, size_t first)
{
    for (size_t i = first; i < count; ++i)
    {
        Joint &joint = joints[i];
        if (joint.parent < 0)
        {
            joint.origin = joint.offset;
            joint.world = joint.local;
            continue;
        }
        const Joint &parent = joints[joint.parent];
        joint.world = product(parent.world, joint.local);
        const double *v = joint.offset.v;
        for (unsigned int k = 0; k < 3; ++k)
        {
            const double *r = parent.world.m + 3*k;
            joint.origin.v[k] = r[0]*v[0] + r[1]*v[1] + r[2]*v[2] + parent.origin.v[k];
        }
    }
}


/* EN: Return a minus b in world coordinates. / RU: Вернуть мировую разность a и b. */
inline Point difference(const Point &a, const Point &b)
{
    const Point p = {{a.v[0]-b.v[0], a.v[1]-b.v[1], a.v[2]-b.v[2]}};
    return p;
}


/* EN: Scalar product of a and b. / RU: Скалярное произведение a и b. */
inline double dot(const Point &a, const Point &b)
{
    return a.v[0]*b.v[0] + a.v[1]*b.v[1] + a.v[2]*b.v[2];
}


/* EN: Right-handed cross product of a and b. / RU: Векторное произведение a и b. */
inline Point cross(const Point &a, const Point &b)
{
    const Point p = {{a.v[1]*b.v[2]-a.v[2]*b.v[1], a.v[2]*b.v[0]-a.v[0]*b.v[2],
                      a.v[0]*b.v[1]-a.v[1]*b.v[0]}};
    return p;
}


/* EN: Rotate the parent of child towards goal, preserving length. For opposite
 * directions choose a perpendicular axis. Recompute the dependent world poses.
 * RU: Повернуть родителя child к goal с сохранением длины. Для встречных направлений
 * выбрать перпендикуляр. Пересчитать зависимые мировые преобразования. */
inline void aim(Joint *joints, size_t count, size_t child, const Point &goal)
{
    const int bone = joints[child].parent;
    Joint &j = joints[bone];
    const Point a = difference(joints[child].origin, j.origin);
    const Point b = difference(goal, j.origin);
    const double la = std::sqrt(dot(a,a));
    const double lb = std::sqrt(dot(b,b));
    if (la < 1e-6 || lb < 1e-6)
    {
        return;
    }
    const double c = std::max(-1.0, std::min(1.0, dot(a,b)/(la*lb)));
    if (c > 0.999999999)
    {
        return;
    }
    Point axis = cross(a,b);
    double n = std::sqrt(dot(axis,axis));
    if (n < 1e-7)
    {
        const Point horizontal = {{1,0,0}};
        const Point vertical = {{0,1,0}};
        axis = cross(a, std::fabs(a.v[0]) < la*0.8 ? horizontal : vertical);
        n = std::sqrt(dot(axis,axis));
    }
    const Point unit = {{axis.v[0]/n,axis.v[1]/n,axis.v[2]/n}};
    axis = unit;
    if (j.parent >= 0)
    {
        const double *p = joints[j.parent].world.m;
        for (unsigned int k = 0; k < 3; ++k)
        {
            axis.v[k] = p[k]*unit.v[0] + p[k+3]*unit.v[1] + p[k+6]*unit.v[2];
        }
    }
    const double x = axis.v[0];
    const double y = axis.v[1];
    const double z = axis.v[2];
    const double s = std::sqrt(std::max(0.0, 1-c*c));
    const double h = 1-c;
    const Matrix delta = {{c+x*x*h,x*y*h-z*s,x*z*h+y*s,
                           y*x*h+z*s,c+y*y*h,y*z*h-x*s,
                           z*x*h-y*s,z*y*h+x*s,c+z*z*h}};
    j.local = product(delta, j.local);
    j.edited = true;
    forward(joints,count,bone);
}


/* EN: Place tip at target in the current bend plane, clamping unreachable goals.
 * Return false for a degenerate two-link chain. No script data is changed.
 * RU: Поставить tip в target в текущей плоскости сгиба с ограничением досягаемости.
 * Вырожденная цепочка даёт отказ. Входные данные скрипта остаются неизменными. */
inline bool reach(Joint *joints, size_t count, size_t tip, const Point &target, bool two)
{
    const int middle = joints[tip].parent;
    const int base = joints[middle].parent;
    if (!two || base < 1)
    {
        aim(joints,count,tip,target);
        return true;
    }
    const Point start = joints[base].origin;
    const Point first = difference(joints[middle].origin, start);
    const Point last = difference(joints[tip].origin, joints[middle].origin);
    Point direction = difference(target, start);
    const double l1 = std::sqrt(dot(first,first));
    const double l2 = std::sqrt(dot(last,last));
    double d = std::sqrt(dot(direction,direction));
    if (l1 < 1e-5 || l2 < 1e-5 || d < 1e-5)
    {
        return false;
    }
    for (unsigned int k = 0; k < 3; ++k)
    {
        direction.v[k] /= d;
    }
    d = std::max(std::fabs(l1-l2)+1e-6, std::min(l1+l2-1e-6,d));
    const double along = (l1*l1-l2*l2+d*d)/(2*d);
    const double height = std::sqrt(std::max(0.0,l1*l1-along*along));
    const double offset = dot(first,direction);
    Point bend;
    for (unsigned int k = 0; k < 3; ++k)
    {
        bend.v[k] = first.v[k]-offset*direction.v[k];
    }
    double n = std::sqrt(dot(bend,bend));
    if (n < 1e-6)
    {
        const Point depth = {{0,0,1}};
        const Point horizontal = {{1,0,0}};
        bend = cross(direction, std::fabs(direction.v[2]) < 0.8 ? depth : horizontal);
        n = std::sqrt(dot(bend,bend));
    }
    Point elbow;
    Point end;
    for (unsigned int k = 0; k < 3; ++k)
    {
        elbow.v[k] = start.v[k]+direction.v[k]*along+bend.v[k]*height/n;
        end.v[k] = start.v[k]+direction.v[k]*d;
    }
    aim(joints,count,middle,elbow);
    aim(joints,count,tip,end);
    return true;
}
}
#endif
