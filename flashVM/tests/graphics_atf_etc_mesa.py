# Copyright (c) 2026 bhgv
# EN: Optional Linux surfaceless Mesa ETC1 cross-check of independent C90 colors.
# RU: Необязательная проверка цветов C90 ETC1 через Linux Mesa без окна.
import ctypes as C
import os
import sys


I = C.c_int       # GL/EGL signed integer / Знаковое целое GL/EGL.
U = C.c_uint      # GL/EGL unsigned integer / Беззнаковое целое.
P = C.c_void_p    # Opaque pointer / Непрозрачный указатель.
S = C.c_char_p    # C string / C-строка.


# EN: Raise an explicit failure with the affected operation.
# RU: Вернуть явную ошибку с названием операции.
def check(ok, operation):
    if not ok:
        raise RuntimeError(operation)


# EN: Bind one host driver symbol with exact C argument types.
# RU: Связать символ драйвера с точными типами C.
def bind(lib, name, result, *args):
    function = getattr(lib, name)
    function.restype = result
    function.argtypes = args
    return function


# EN: EGL pbuffer context, forced software driver; release it on all paths.
# RU: Контекст EGL pbuffer с программным драйвером, освобождение при любом исходе.
def verify():
    os.environ["EGL_PLATFORM"] = "surfaceless"
    os.environ["LIBGL_ALWAYS_SOFTWARE"] = "1"
    egl = C.CDLL("libEGL.so.1")
    gl = C.CDLL("libGLESv2.so.2")
    get_display = bind(egl, "eglGetDisplay", P, P)
    init = bind(egl, "eglInitialize", U, P, C.POINTER(I), C.POINTER(I))
    choose = bind(egl, "eglChooseConfig", U, P, C.POINTER(I), C.POINTER(P), I, C.POINTER(I))
    api = bind(egl, "eglBindAPI", U, U)
    pbuffer = bind(egl, "eglCreatePbufferSurface", P, P, P, C.POINTER(I))
    make_context = bind(egl, "eglCreateContext", P, P, P, P, C.POINTER(I))
    make_current = bind(egl, "eglMakeCurrent", U, P, P, P, P)
    free_surface = bind(egl, "eglDestroySurface", U, P, P)
    free_context = bind(egl, "eglDestroyContext", U, P, P)
    terminate = bind(egl, "eglTerminate", U, P)
    display = get_display(None)
    major, minor = I(), I()
    if not display or not init(display, C.byref(major), C.byref(minor)):
        print("SKIP: no surfaceless EGL")
        return 77
    surface, context = None, None
    try:
        # EN: Pbuffer, GLES2, RGBA8; EGL field values from the standard.
        # RU: Pbuffer, GLES2, RGBA8; значения полей стандарта EGL.
        check(api(0x30a0), "eglBindAPI")
        attrs = (I * 13)(0x3033, 1, 0x3040, 4, 0x3024, 8, 0x3023, 8,
                         0x3022, 8, 0x3021, 8, 0x3038)
        config, count = P(), I()
        if not choose(display, attrs, C.byref(config), 1, C.byref(count)) or not count.value:
            print("SKIP: no RGBA8 GLES2 pbuffer configuration")
            return 77
        surface = pbuffer(display, config, (I * 5)(0x3057, 8, 0x3056, 4, 0x3038))
        context = make_context(display, config, None, (I * 3)(0x3098, 2, 0x3038))
        check(surface and context and make_current(display, surface, surface, context),
              "EGL context/pbuffer creation")
        get_string = bind(gl, "glGetString", S, U)
        print("Renderer:", get_string(0x1f01).decode())
        if b"GL_OES_compressed_ETC1_RGB8_texture" not in get_string(0x1f03).split():
            print("SKIP: ETC1 extension absent")
            return 77
        draw(gl, False)
        draw(gl, True)
        return 0
    finally:
        make_current(display, None, None, None)
        if context:
            free_context(display, context)
        if surface:
            free_surface(display, surface)
        terminate(display)


# EN: Compile a shader for the current context, checking its compile status.
# RU: Скомпилировать шейдер текущего контекста и проверить статус.
def shader(gl, kind, text):
    create = bind(gl, "glCreateShader", U, U)
    source = bind(gl, "glShaderSource", None, U, I, C.POINTER(S), C.POINTER(I))
    compile_shader = bind(gl, "glCompileShader", None, U)
    status = bind(gl, "glGetShaderiv", None, U, U, C.POINTER(I))
    handle = create(kind)
    value = S(text)
    source(handle, 1, C.byref(value), None)
    compile_shader(handle)
    result = I()
    status(handle, 0x8b81, C.byref(result))
    check(result.value, "shader compile")
    return handle


# EN: Draw independent ETC1 blocks or two planes as in the two native fixtures.
# The context owns all GL resources; verify every pixel from glReadPixels.
# RU: Нарисовать независимые блоки ETC1 или две плоскости как в нативных тестах.
# Контекст владеет ресурсами GL; проверить все пиксели glReadPixels.
def draw(gl, dual):
    new_program = bind(gl, "glCreateProgram", U)
    attach = bind(gl, "glAttachShader", None, U, U)
    attribute = bind(gl, "glBindAttribLocation", None, U, U, S)
    link = bind(gl, "glLinkProgram", None, U)
    program_status = bind(gl, "glGetProgramiv", None, U, U, C.POINTER(I))
    use = bind(gl, "glUseProgram", None, U)
    program = new_program()
    attach(program, shader(gl, 0x8b31, b"attribute vec2 pos; varying vec2 uv;"
                                      b"void main(){uv=(pos+1.0)*0.5;gl_Position=vec4(pos,0,1);}"))
    fragment = b"precision highp float; varying vec2 uv; uniform sampler2D tex;"
    if dual:
        fragment += (b"uniform sampler2D alphaTex; void main(){"
                     b"gl_FragColor=vec4(texture2D(tex,uv).rgb,texture2D(alphaTex,uv).r);}")
    else:
        fragment += b"void main(){gl_FragColor=texture2D(tex,uv);}"
    attach(program, shader(gl, 0x8b30, fragment))
    attribute(program, 0, b"pos")
    link(program)
    result = I()
    program_status(program, 0x8b82, C.byref(result))
    check(result.value, "program link")
    use(program)
    # EN: Upload original wire bytes directly through the ETC1 GL extension.
    # RU: Загрузить независимые байты через расширение ETC1 GL.
    generate = bind(gl, "glGenTextures", None, I, C.POINTER(U))
    bind_texture = bind(gl, "glBindTexture", None, U, U)
    parameter = bind(gl, "glTexParameteri", None, U, U, I)
    image = bind(gl, "glCompressedTexImage2D", None, U, I, U, I, I, I, I, P)
    active = bind(gl, "glActiveTexture", None, U)
    location = bind(gl, "glGetUniformLocation", I, U, S)
    uniform = bind(gl, "glUniform1i", None, I, I)
    wire = bytes([0x4e, 0xb3, 0x98, 0x80, 0xcc, 0xcc, 0xaa, 0xaa,
                  0xe4, 0x22, 0x18, 0x5f, 0xff, 0x00, 0xf0, 0xf0])
    rgb_wire = bytes([0xff,0,0,0,0,0,0,0, 0,0,0xff,0,0,0,0,0])
    planes = [(b"tex", rgb_wire if dual else wire)]
    if dual:
        planes.append((b"alphaTex", wire))
    for unit, (name, payload) in enumerate(planes):
        texture = U()
        generate(1, C.byref(texture))
        active(0x84c0 + unit)  # GL_TEXTURE0 + unit.
        bind_texture(0x0de1, texture)  # GL_TEXTURE_2D.
        parameter(0x0de1, 0x2801, 0x2600)  # MIN_FILTER, NEAREST.
        parameter(0x0de1, 0x2800, 0x2600)  # MAG_FILTER, NEAREST.
        parameter(0x0de1, 0x2802, 0x812f)  # WRAP_S, CLAMP_TO_EDGE.
        parameter(0x0de1, 0x2803, 0x812f)  # WRAP_T, CLAMP_TO_EDGE.
        data = C.create_string_buffer(payload)
        image(0x0de1, 0, 0x8d64, 8, 4, 0, len(payload), C.cast(data, P))  # ETC1_RGB8_OES.
        uniform(location(program, name), unit)
    error = bind(gl, "glGetError", U)
    check(not error(), "compressed texture upload")
    viewport = bind(gl, "glViewport", None, I, I, I, I)
    enable = bind(gl, "glEnableVertexAttribArray", None, U)
    pointer = bind(gl, "glVertexAttribPointer", None, U, I, U, C.c_ubyte, I, P)
    draw_arrays = bind(gl, "glDrawArrays", None, U, I, I)
    read = bind(gl, "glReadPixels", None, I, I, I, I, U, U, P)
    vertices = (C.c_float * 8)(-1, -1, 1, -1, -1, 1, 1, 1)  # Fullscreen quad / Весь кадр.
    enable(0)
    pointer(0, 2, 0x1406, 0, 0, C.cast(vertices, P))  # GL_FLOAT.
    viewport(0, 0, 8, 4)
    draw_arrays(5, 0, 4)  # GL_TRIANGLE_STRIP.
    pixels = (C.c_ubyte * 128)()
    read(0, 0, 8, 4, 0x1908, 0x1401, C.cast(pixels, P))  # GL_RGBA/UNSIGNED_BYTE.
    check(not error(), "draw/readback")
    # EN: Same independent fixture, u=0/v=0 maps to first stored pixel.
    # RU: Тот же независимый эталон, u=0/v=0 — первый сохранённый пиксель.
    left = [(86, 205, 171), (128, 247, 213), (50, 169, 135), (8, 127, 93)]
    right = [(240, 53, 138), (246, 59, 144), (236, 49, 134), (230, 43, 128)]
    top = [(240, 42, 33), (255, 62, 53), (222, 24, 15), (202, 4, 0)]
    bottom = [(245, 96, 71), (255, 232, 207), (151, 2, 0), (15, 0, 0)]
    for y in range(4):
        for x in range(8):
            color = left[y] if x < 2 else right[y] if x < 4 else top[x-4] if y < 2 else bottom[x-4]
            offset = (y * 8 + x) * 4
            expected = ((255, 2, 2) if x < 4 else (2, 2, 255)) + (color[0],) if dual else color + (255,)
            check(tuple(pixels[offset:offset+4]) == expected, "pixel %d,%d" % (x, y))
    print("Mesa %s vs CPU fixture: all 32 pixels exact" % ("dual ETC1" if dual else "ETC1"))


if __name__ == "__main__":
    try:
        sys.exit(verify())
    except OSError as error:
        print("SKIP: driver unavailable:", error)
        sys.exit(77)
    except RuntimeError as error:
        print("FAIL:", error, file=sys.stderr)
        sys.exit(1)
