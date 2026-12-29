/* Copyright (c) 2026 bhgv
 * EN: SWF20–28 profile matching guest. / RU: Гостевой код проверки профилей SWF20–28.
 */
/* EN: Author fixed guest entry points and dynamic membership on the real SWF version.
 * RU: Авторские гостевые входы и динамическое наличие в реальной версии SWF. */
Bytes film(unsigned char version)
{
    const char *names[] = {"flash.display3D","Context3DProfile","BASELINE_EXTENDED","profile",
        "hasOwnProperty","requestContext3D","requestContext3DMatchingProfiles","length","trace","type",
        "resolve","extended","readProfile","has","inMember","request","match","noArg","lengthOf","write","listener","standardConstant",
        "limitedConstant","extendedStandard","STANDARD","STANDARD_CONSTRAINED","STANDARD_EXTENDED"};
    const unsigned char prefix[] = {16,0,46,0,0,0,0,28};
    Bytes abc(prefix,prefix+sizeof(prefix));
    for (size_t i = 0; i < sizeof(names)/sizeof(*names); ++i)
    {
        string(abc,names[i]);
    }
    const unsigned char namespaces[] = {3,0x16,0,0x16,1,0,28};
    abc.insert(abc.end(),namespaces,namespaces+sizeof(namespaces));
    for (unsigned char i = 1; i < 28; ++i)
    {
        const unsigned char name[] = {7,static_cast<unsigned char>(i == 2 ? 2 : 1),i};
        abc.insert(abc.end(),name,name+sizeof(name));
    }
    abc.push_back(End);
    const unsigned char counts[] = {0,0,1,1,2,2,3,2,1,1,2,1,1,1,1};
    for (size_t i = 0; i < End; ++i)
    {
        abc.push_back(counts[i]);
        abc.insert(abc.end(),counts[i]+3,0);
    }
    const unsigned char script[] = {0,0,1,0,End-1};
    abc.insert(abc.end(),script,script+sizeof(script));
    for (unsigned char i = 1; i < End; ++i)
    {
        const unsigned char trait[] = {static_cast<unsigned char>(10+i),0,i,0,0};
        abc.insert(abc.end(),trait,trait+sizeof(trait));
    }
    abc.push_back(End);
    Bytes init;
    init.push_back(0xd0);
    init.push_back(0x30);
    for (unsigned char i = 1; i < End; ++i)
    {
        const unsigned char code[] = {0xd0,0x40,i,0x6d,i};
        init.insert(init.end(),code,code+sizeof(code));
    }
    init.push_back(0x47);
    body(abc,0,2,1,0,1,&init[0],init.size());
    const unsigned char resolve[] = {0x60,2,0x48};
    const unsigned char extended[] = {0xd1,0x66,3,0x48};
    const unsigned char profile[] = {0xd1,0x66,4,0x48};
    const unsigned char has[] = {0xd1,0xd2,0x46,5,1,0x48};
    const unsigned char in[] = {0xd2,0xd1,0xb4,0x48};
    const unsigned char request[] = {0xd1,0xd2,0xd3,0x4f,6,2,0x47};
    const unsigned char match[] = {0xd1,0xd2,0x4f,7,1,0x47};
    const unsigned char noarg[] = {0xd1,0x4f,7,0,0x47};
    const unsigned char length[] = {0xd1,0x66,7,0x66,8,0x48};
    const unsigned char write[] = {0xd1,0xd2,0x61,4,0x47};
    const unsigned char listener[] = {0x5d,9,0xd1,0x66,10,0x4f,9,1,0x47};
    const unsigned char standard[] = {0xd1,0x66,25,0x48};
    const unsigned char limited[] = {0xd1,0x66,26,0x48};
    const unsigned char future[] = {0xd1,0x66,27,0x48};
    const unsigned char *code[] = {resolve,extended,profile,has,in,request,match,noarg,length,write,listener,standard,limited,future};
    const size_t sizes[] = {sizeof(resolve),sizeof(extended),sizeof(profile),sizeof(has),sizeof(in),sizeof(request),
        sizeof(match),sizeof(noarg),sizeof(length),sizeof(write),sizeof(listener),sizeof(standard),sizeof(limited),sizeof(future)};
    for (unsigned char i = 1; i < End; ++i)
    {
        body(abc,i,4,counts[i]+1,1,1,code[i-1],sizes[i-1]);
    }
    return movie(abc,0,false,version);
}
