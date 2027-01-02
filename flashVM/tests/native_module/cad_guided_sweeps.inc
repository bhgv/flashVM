/* Copyright (c) 2027 bhgv
 * EN: Real CAD module tests for auxiliary and support-surface frames.
 * RU: Проверки реперов второй направляющей и опорной поверхности.
 */


/* EN: Check both guide correspondence modes, actual contact, and a support
 * edge sharing topology with its face. Wrong handles must not publish a solid.
 * RU: Проверить два соответствия направляющей, контакт и опорное ребро
 * с общей топологией грани. Неверные handle не должны создавать тело. */
bool guided_sweeps(FVM_Context *context,const std::string &box)
{
    std::string spine,guide,section,circle,end,support,edge,result,mesh;
    CHECK(string_result(context,"wire",Args()<<"0 0 0 0 0 5"<<0.0,spine));
    CHECK(string_result(context,"wire",Args()<<"1 0 0 1 0 5"<<0.0,guide));
    CHECK(square(context,-1,1,0,section));
    CHECK(string_result(context,"circle",Args()<<0.0<<0.0<<0.0<<0.0<<0.0<<1.0<<1.0,circle));
    for (int ratio=0;ratio<2;++ratio)
    {
        CHECK(string_result(context,"sweepSections",Args()<<spine<<1.0<<5.0<<0.0<<0.0<<guide<<static_cast<double>(ratio)<<0.0<<section,result));
        CHECK(near_volume(context,result,20.0,1e-5));
        CHECK(string_result(context,"sweepSections",Args()<<spine<<1.0<<5.0<<0.0<<0.0<<guide<<static_cast<double>(ratio)<<1.0<<circle,result));
        CHECK(near_volume(context,result,5*std::acos(-1.0),1e-3));
    }
    CHECK(square(context,-2,2,5,end));
    CHECK(string_result(context,"sweepSections",Args()<<spine<<1.0<<5.0<<0.0<<0.0<<guide<<1.0<<0.0<<section<<end,result));
    CHECK(near_volume(context,result,140.0/3.0,1e-4));
    CHECK(string_result(context,"wire",Args()<<"0 0 0 0 0 5 0 3 5 0 3 0"<<1.0,support));
    CHECK(string_result(context,"face",Args()<<support,support));
    CHECK(string_result(context,"edgePath",Args()<<support<<1.0,edge));
    CHECK(string_result(context,"sweepSections",Args()<<edge<<1.0<<6.0<<0.0<<0.0<<support<<section,result));
    CHECK(near_volume(context,result,20.0,1e-5));
    CHECK(string_result(context,"mesh",Args()<<result<<0.1<<0.3,mesh));
    CHECK(mesh.find("\nf ")!=std::string::npos);
    FVM_Value invalid;
    CHECK(invoke(context,"edgePath",Args()<<support<<0.0,invalid,FVM_INVALID_ARGUMENT));
    CHECK(invoke(context,"edgePath",Args()<<support<<1.1,invalid,FVM_INVALID_ARGUMENT));
    CHECK(invoke(context,"edgePath",Args()<<support<<5.0,invalid,FVM_NOT_FOUND));
    CHECK(invoke(context,"sweepSections",Args()<<spine<<1.0<<6.0<<0.0<<0.0<<support<<section,invalid,FVM_INVALID_ARGUMENT));
    CHECK(invoke(context,"sweepSections",Args()<<edge<<1.0<<6.0<<0.0<<0.0<<box<<section,invalid,FVM_INVALID_ARGUMENT));
    CHECK(invoke(context,"sweepSections",Args()<<spine<<1.0<<5.0<<0.0<<0.0<<spine<<1.0<<0.0<<section,invalid,FVM_INVALID_ARGUMENT));
    CHECK(invoke(context,"sweepSections",Args()<<spine<<1.0<<5.0<<0.0<<0.0<<guide<<2.0<<0.0<<section,invalid,FVM_INVALID_ARGUMENT));
    CHECK(invoke(context,"sweepSections",Args()<<spine<<1.0<<5.0<<0.0<<0.0<<guide<<1.0<<2.0<<section,invalid,FVM_INVALID_ARGUMENT));
    CHECK(invoke(context,"sweepSections",Args()<<spine<<1.0<<5.0<<0.0<<0.0<<box<<1.0<<0.0<<section,invalid,FVM_INVALID_ARGUMENT));
    // EN: The cylindrical side carries exact circular edge p-curves.
    // RU: На боковой грани цилиндра есть точные окружности в её UV.
    std::string base,cylinder,tube,side,rim,profile;
    CHECK(string_result(context,"circle",Args()<<0.0<<0.0<<0.0<<0.0<<0.0<<1.0<<3.0,base));
    CHECK(string_result(context,"face",Args()<<base,base));
    CHECK(string_result(context,"extrude",Args()<<base<<0.0<<0.0<<5.0,cylinder));
    CHECK(string_result(context,"faceAt",Args()<<cylinder<<1.0,side));
    CHECK(string_result(context,"edgePath",Args()<<side<<2.0,rim));
    CHECK(string_result(context,"circle",Args()<<3.0<<0.0<<0.0<<0.0<<1.0<<0.0<<0.5,profile));
    CHECK(string_result(context,"sweepSections",Args()<<rim<<1.0<<6.0<<1.0<<1.0<<side<<profile,tube));
    const double pi=std::acos(-1.0);
    CHECK(near_volume(context,tube,1.5*pi*pi,1e-3));
    CHECK(near_volume(context,box,1000,1e-6));
    std::printf("PASS auxiliary guide and support frame\n");
    return true;
}
