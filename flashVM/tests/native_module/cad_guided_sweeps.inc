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
    CHECK(invoke(context,"sweepSections",Args()<<spine<<1.0<<5.0<<0.0<<0.0<<guide<<1.0<<3.0<<section,invalid,FVM_INVALID_ARGUMENT));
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


/* EN: Check both end planes of an exact ruled square, including the guide
 * touching its side at the initial and final heights. The OBJ is read only
 * as a display check; the exact volume is measured separately.
 * RU: Проверить габариты линейчатого квадрата по двум торцам, включая
 * касание направляющей. OBJ — проверка отображения; объём отдельно. */
static bool rail_square_mesh(FVM_Context *context, const std::string &shape)
{
    std::string mesh;
    CHECK(string_result(context,"mesh",Args()<<shape<<0.1<<0.2,mesh));
    std::istringstream lines(mesh);
    std::string line;
    unsigned int bottom=0,top=0;
    double bottom_width=0,top_width=0;
    while (std::getline(lines,line))
    {
        if (line.compare(0,2,"v ")!=0)
        {
            continue;
        }
        std::istringstream vertex(line.substr(2));
        double x,y,z;
        CHECK(vertex>>x>>y>>z);
        if (std::fabs(z)<1e-6)
        {
            CHECK(std::fabs(x)<=1.000001 && std::fabs(y)<=1.000001);
            bottom_width=std::max(bottom_width,std::max(std::fabs(x),std::fabs(y)));
            ++bottom;
        }
        else if (std::fabs(z-5.0)<1e-6)
        {
            CHECK(std::fabs(x)<=2.000001 && std::fabs(y)<=2.000001);
            top_width=std::max(top_width,std::max(std::fabs(x),std::fabs(y)));
            ++top;
        }
        CHECK(z>=-1e-6 && z<=5.000001);
    }
    CHECK(bottom>=4 && top>=4);
    CHECK(std::fabs(bottom_width-1.0)<1e-6 && std::fabs(top_width-2.0)<1e-6);
    return true;
}


/* EN: Verify straight-rail linear width, exact frustum volume, shell output,
 * invalid combinations and independent handles. Release the test's shapes.
 * RU: Проверить линейную ширину, объём усечённого конуса, оболочку,
 * недопустимые комбинации и независимость handle. Освободить фигуры теста. */
static bool boundary_sweeps(FVM_Context *context)
{
    std::string spine,guide,section,circle,result,reverse,back,wide,shifted,miss,crossed,polyline,open,away;
    FVM_Value ignored;
    CHECK(string_result(context,"wire",Args()<<"0 0 0 0 0 5"<<0.0,spine));
    CHECK(string_result(context,"wire",Args()<<"1 0 0 2 0 5"<<0.0,guide));
    CHECK(square(context,-1,1,0,section));
    CHECK(string_result(context,"circle",Args()<<0.0<<0.0<<0.0<<0.0<<0.0<<1.0<<1.0,circle));
    for (int ratio=0;ratio<2;++ratio)
    {
        CHECK(string_result(context,"sweepSections",Args()<<spine<<1.0<<5.0<<0.0<<0.0<<guide<<static_cast<double>(ratio)<<2.0<<section,result));
        CHECK(near_volume(context,result,140.0/3.0,1e-5));
        CHECK(rail_square_mesh(context,result));
        CHECK(invoke(context,"drop",Args()<<result,ignored));
        CHECK(string_result(context,"sweepSections",Args()<<spine<<1.0<<5.0<<0.0<<0.0<<guide<<static_cast<double>(ratio)<<2.0<<circle,result));
        CHECK(near_volume(context,result,35.0*std::acos(-1.0)/3.0,1e-4));
        CHECK(invoke(context,"drop",Args()<<result,ignored));
    }
    CHECK(string_result(context,"wire",Args()<<"1 0 0 0 0 0 0 -1 0"<<0.0,open));
    CHECK(string_result(context,"sweepSections",Args()<<spine<<0.0<<5.0<<0.0<<0.0<<guide<<1.0<<2.0<<open,result));
    CHECK(rail_square_mesh(context,result));
    CHECK(invoke(context,"drop",Args()<<result,ignored));
    CHECK(string_result(context,"wire",Args()<<"2 0 5 1 0 0"<<0.0,reverse));
    CHECK(string_result(context,"wire",Args()<<"0 0 5 0 0 0"<<0.0,back));
    CHECK(square(context,-2,2,5,wide));
    CHECK(string_result(context,"sweepSections",Args()<<back<<1.0<<5.0<<0.0<<0.0<<reverse<<1.0<<2.0<<wide,result));
    CHECK(near_volume(context,result,140.0/3.0,1e-5));
    CHECK(rail_square_mesh(context,result));
    CHECK(invoke(context,"drop",Args()<<result,ignored));
    CHECK(string_result(context,"wire",Args()<<"1 0 0.1 2 0 5"<<0.0,shifted));
    CHECK(string_result(context,"wire",Args()<<"0.5 0 0 1 0 5"<<0.0,miss));
    CHECK(string_result(context,"wire",Args()<<"1 0 0 -2 0 5"<<0.0,crossed));
    CHECK(string_result(context,"wire",Args()<<"0 0 0 0 0 2 0 0 5"<<0.0,polyline));
    CHECK(square(context,-1,1,1,away));
    const std::string invalid_guides[]={reverse,shifted,miss,crossed};
    for (size_t i=0;i<sizeof(invalid_guides)/sizeof(invalid_guides[0]);++i)
    {
        CHECK(invoke(context,"sweepSections",Args()<<spine<<1.0<<5.0<<0.0<<0.0<<invalid_guides[i]<<1.0<<2.0<<section,ignored,FVM_INVALID_ARGUMENT));
    }
    CHECK(invoke(context,"sweepSections",Args()<<polyline<<1.0<<5.0<<0.0<<0.0<<guide<<1.0<<2.0<<section,ignored,FVM_INVALID_ARGUMENT));
    CHECK(invoke(context,"sweepSections",Args()<<spine<<1.0<<5.0<<0.0<<0.0<<guide<<1.0<<2.0<<away,ignored,FVM_INVALID_ARGUMENT));
    CHECK(invoke(context,"sweepSections",Args()<<spine<<1.0<<5.0<<1.0<<0.0<<guide<<1.0<<2.0<<section,ignored,FVM_INVALID_ARGUMENT));
    CHECK(invoke(context,"sweepSections",Args()<<spine<<1.0<<5.0<<0.0<<1.0<<guide<<1.0<<2.0<<section,ignored,FVM_INVALID_ARGUMENT));
    CHECK(invoke(context,"sweepSections",Args()<<spine<<1.0<<5.0<<0.0<<0.0<<guide<<1.0<<2.0<<open,ignored,FVM_INVALID_ARGUMENT));
    CHECK(invoke(context,"sweepSections",Args()<<spine<<1.0<<5.0<<0.0<<0.0<<guide<<1.0<<2.0<<section<<away,ignored,FVM_INVALID_ARGUMENT));
    CHECK(string_result(context,"sweepSections",Args()<<spine<<1.0<<0.0<<0.0<<0.0<<section,result));
    CHECK(near_volume(context,result,20.0,1e-6));
    const std::string shapes[]={spine,guide,section,circle,result,reverse,back,wide,shifted,miss,crossed,polyline,open,away};
    for (size_t i=0;i<sizeof(shapes)/sizeof(shapes[0]);++i)
    {
        CHECK(invoke(context,"drop",Args()<<shapes[i],ignored));
    }
    std::printf("PASS straight rail width, two correspondence flags, ruled shell and rejections\n");
    return true;
}
