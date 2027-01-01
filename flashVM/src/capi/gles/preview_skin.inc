/* Copyright (c) 2027 bhgv
 * EN: Keep bind positions, five influences and material in a static VBO. Each new
 * pose sends only affine rows. Derivatives recover the deformed face normal.
 * RU: Хранить исходные позиции, пять весов и материал в статическом VBO. Для позы
 * передавать только строки матриц. Нормаль грани получать из производных.
 */
const char SkinVertex[] =
    "#version 300 es\n"
    "precision highp float;\n"
    "layout(location=0) in vec3 position;\n"
    "layout(location=1) in vec3 rgb;\n"
    "layout(location=2) in vec4 joints;\n"
    "layout(location=3) in vec4 weights;\n"
    "layout(location=4) in vec2 residual;\n"
    "uniform vec4 bones[192];\n"
    "uniform vec4 rows[3];\n"
    "uniform vec4 viewport;\n"
    "smooth out vec3 viewPoint;\n"
    "flat out vec3 material;\n"
    "vec3 influence(float bone){\n"
    "  int i=3*int(bone);\n"
    "  vec4 p=vec4(position,1.0);\n"
    "  return vec3(dot(bones[i],p),dot(bones[i+1],p),dot(bones[i+2],p));\n"
    "}\n"
    "void main(){\n"
    "  vec3 v=influence(joints.x)*weights.x;\n"
    "  if(weights.y>0.0) v+=influence(joints.y)*weights.y;\n"
    "  if(weights.z>0.0) v+=influence(joints.z)*weights.z;\n"
    "  if(weights.w>0.0) v+=influence(joints.w)*weights.w;\n"
    "  if(residual.y>0.0) v+=influence(residual.x)*residual.y;\n"
    "  vec3 p=vec3(dot(rows[0].xyz,v),dot(rows[1].xyz,v),dot(rows[2].xyz,v));\n"
    "  viewPoint=p;\n"
    "  material=rgb;\n"
    "  float w=4.0-p.z;\n"
    "  gl_Position=vec4(p.x*viewport.x+w*viewport.z,p.y*viewport.y+w*viewport.w,w-2.0,w);\n"
    "}\n"; /* 64 affine transforms / 64 преобразования. */
const char SkinFragment[] =
    "#version 300 es\n"
    "precision highp float;\n"
    "smooth in vec3 viewPoint;\n"
    "uniform int wire;\n"
    "flat in vec3 material;\n"
    "out vec4 color;\n"
    "void main(){\n"
    "  if(wire!=0){color=vec4(123.0,230.0,237.0,255.0)/255.0; return;}\n"
    "  vec3 n=cross(dFdx(viewPoint),dFdy(viewPoint));\n"
    "  float scale=length(n);\n"
    "  if(scale>0.0) n/=scale;\n"
    "  float light=0.53+0.47*abs(dot(n,vec3(-2.0,3.0,4.0)))/sqrt(29.0);\n"
    "  color=vec4(floor(material*min(1.0,light))/255.0,1.0);\n"
    "}\n"; /* Flat two-sided shading / Двустороннее освещение. */


struct SkinVertexData
{
    GLfloat position[3]; /* Bind point / Исходная точка. */
    GLfloat color[3];    /* Face material / Цвет грани. */
    GLfloat ids[4];      /* Joint indices / Номера костей. */
    GLfloat weights[4];  /* Explicit weights / Явные веса. */
    GLfloat extra[2];    /* Residual influence / Остаток. */
};


/* EN: Link the optional program in the active EGL context. A driver refusal
 * leaves all names with the caller for release before the reference retry.
 * RU: Собрать программу в активном EGL. При отказе драйвера вызывающий код
 * освобождает все имена перед повтором через эталонный путь. */
bool skin_program(const FvmGl *gl, FvmGlesPreview &cache)
{
    GLuint &id = cache.skin_program;
    if (id)
    {
        return true;
    }
    id = gl->glCreateProgram();
    if (!id || !attach(gl,id,GL_VERTEX_SHADER,SkinVertex) || !attach(gl,id,GL_FRAGMENT_SHADER,SkinFragment))
    {
        return false;
    }
    gl->glLinkProgram(id);
    GLint linked = GL_FALSE;
    gl->glGetProgramiv(id,GL_LINK_STATUS,&linked);
    if (linked != GL_TRUE)
    {
        return false;
    }
    cache.skin_rows = gl->glGetUniformLocation(id,"rows[0]");
    cache.skin_viewport = gl->glGetUniformLocation(id,"viewport");
    cache.skin_wire = gl->glGetUniformLocation(id, "wire");
    cache.skin_palette = gl->glGetUniformLocation(id,"bones[0]");
    return cache.skin_rows >= 0 && cache.skin_viewport >= 0 && cache.skin_palette >= 0 && cache.skin_wire >= 0;
}


/* EN: Upload one validated immutable mesh per ticket. Reuse its VAO across poses.
 * Temporary staging memory is freed before any driver error is reported.
 * RU: Загрузить проверенную сетку один раз на номер ревизии. Повторно использовать
 * VAO для других поз. Освободить временную память до возврата ошибки драйвера. */
bool skin_geometry(const FvmGl *gl, FvmGlesPreview &cache, const FvmBitmapSkin &skin, size_t count)
{
    if (!skin.revision || skin.faces.size()*3 != count || !skin.bones ||
        skin.palette.size() != skin.bones || skin.bones > FVM_SKIN_BONES)
    {
        return false;
    }
    if (!cache.skin_array)
    {
        gl->glGenVertexArrays(1,&cache.skin_array);
        gl->glGenBuffers(1,&cache.skin_buffer);
    }
    if (!cache.skin_array || !cache.skin_buffer)
    {
        return false;
    }
    gl->glBindVertexArray(cache.skin_array);
    if (cache.skin_revision == skin.revision)
    {
        return true;
    }
    SkinVertexData *data = static_cast<SkinVertexData *>(std::calloc(count,sizeof(SkinVertexData)));
    if (!data)
    {
        return false;
    }
    for (size_t i = 0; i < count; ++i)
    {
        const FvmSkinFace &face = skin.faces[i/3];
        const FvmSkinPoint &p = skin.points[face.indices[i%3]];
        SkinVertexData &row = data[i];
        for (size_t k = 0; k < 3; ++k)
        {
            row.position[k] = static_cast<GLfloat>(p.rest[k]);
            row.color[k] = static_cast<GLfloat>((face.rgb >> (8*(2-k))) & 255U);
        }
        for (size_t k = 0; k < p.length/2; ++k)
        {
            (k < 4 ? row.ids[k] : row.extra[0]) = static_cast<GLfloat>(p.links[2*k]);
            (k < 4 ? row.weights[k] : row.extra[1]) = static_cast<GLfloat>(p.links[2*k+1]);
        }
    }
    gl->glBindBuffer(GL_ARRAY_BUFFER,cache.skin_buffer);
    gl->glBufferData(GL_ARRAY_BUFFER,count*sizeof(SkinVertexData),data,GL_STATIC_DRAW);
    std::free(data);
    const GLint widths[] = {3,3,4,4,2};
    const size_t offsets[] = {offsetof(SkinVertexData,position),offsetof(SkinVertexData,color),
        offsetof(SkinVertexData,ids),offsetof(SkinVertexData,weights),offsetof(SkinVertexData,extra)};
    for (GLuint i = 0; i < sizeof(widths)/sizeof(widths[0]); ++i)
    {
        gl->glEnableVertexAttribArray(i);
        gl->glVertexAttribPointer(i,widths[i],GL_FLOAT,GL_FALSE,sizeof(SkinVertexData),
            reinterpret_cast<const void *>(offsets[i]));
    }
    if (gl->glGetError() != GL_NO_ERROR)
    {
        return false;
    }
    cache.skin_revision = skin.revision;
    if (cache.skin_uploads != static_cast<size_t>(-1))
    {
        ++cache.skin_uploads;
    }
    return true;
}


/* EN: Collapse the two pivots into one translation and upload only live joints.
 * RU: Свести два центра к одному переносу и передать только используемые суставы. */
void skin_uniforms(const FvmGl *gl, FvmGlesPreview &cache, const FvmBitmapSkin &skin)
{
    GLfloat transforms[FVM_SKIN_BONES][FVM_SKIN_GL_ROWS][4];
    for (size_t i = 0; i < skin.bones; ++i)
    {
        const double *m = skin.palette[i].v;
        for (size_t k = 0; k < FVM_SKIN_GL_ROWS; ++k)
        {
            const double *r = m+3*k;
            GLfloat *dest = transforms[i][k];
            for (size_t j = 0; j < 3; ++j)
            {
                dest[j] = static_cast<GLfloat>(r[j]);
            }
            dest[3] = static_cast<GLfloat>(m[12+k]-(r[0]*m[9]+r[1]*m[10]+r[2]*m[11]));
        }
    }
    /* EN: Camera and wire changes preserve the program's joint uniforms.
     * Compare the exact packed rows, independent of owner-local mesh tickets.
     * RU: Камера и режим каркаса не меняют матриц костей в программе.
     * Сравнить готовые строки независимо от номера сетки в конкретной VM. */
    const size_t bytes = skin.bones * sizeof(transforms[0]);
    if (cache.palette_bones != skin.bones || std::memcmp(cache.palette, transforms, bytes))
    {
        gl->glUniform4fv(cache.skin_palette, static_cast<GLsizei>(skin.bones * FVM_SKIN_GL_ROWS), transforms[0][0]);
        std::memcpy(cache.palette, transforms, bytes);
        cache.palette_bones = skin.bones;
        if (cache.palette_uploads != static_cast<size_t>(-1))
        {
            ++cache.palette_uploads;
        }
    }
    if (cache.skin_draws != static_cast<size_t>(-1))
    {
        ++cache.skin_draws;
    }
}
