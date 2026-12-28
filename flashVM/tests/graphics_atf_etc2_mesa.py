# Copyright (c) 2026 bhgv
# EN: Differential ETC2/EAC C90 vs Mesa GLES3 software driver, deterministic blocks.
# RU: Дифференциальная проверка ETC2/EAC C90 и Mesa GLES3, фиксированные блоки.
import ctypes as C
import os
import random
import sys
from graphics_atf_etc_mesa import I, U, P, S, bind, check, shader

SIDE = 256  # Square block grid edge / Сторона сетки блоков.


# EN: Private level layout for the explicitly built decoder, not public ABI.
# RU: Внутренняя разметка уровня специально собранного декодера, не публичный ABI.
class Level(C.Structure):
    _fields_ = [("data", P), ("pvrtc", P), ("etc", P), ("etc2", P),
                ("width", U), ("height", U)]


# EN: Generate bytes for independent 4x4 blocks, track all five color modes.
# RU: Создать независимые блоки 4x4 и учесть все пять цветовых режимов.
def fixture(seed, alpha):
    rng = random.Random(seed)
    wire = bytearray()
    counts = [0] * 5
    for _ in range((SIDE // 4) ** 2):
        color = bytes(rng.randrange(256) for _ in range(8))
        if alpha:
            wire.extend(rng.randrange(256) for _ in range(8))
        wire.extend(color)
        mode = 0
        if color[3] & 2:
            mode = 1
            for i, v in enumerate(color[:3]):
                delta = v & 7
                if delta >= 4:
                    delta -= 8
                if not 0 <= (v >> 3) + delta <= 31:
                    mode = i + 2
                    break
        counts[mode] += 1
    return bytes(wire), counts


# EN: Create one source-independent shader program, vertex VBO and texture.
# RU: Создать независимую программу, VBO вершин и текстуру.
def prepare(gl):
    program = bind(gl, "glCreateProgram", U)()
    attach = bind(gl, "glAttachShader", None, U, U)
    attach(program, shader(gl, 0x8b31, b"attribute vec2 pos; varying vec2 uv;"
                                      b"void main(){uv=(pos+1.0)*0.5;gl_Position=vec4(pos,0,1);}"))
    attach(program, shader(gl, 0x8b30, b"precision highp float; varying vec2 uv; uniform sampler2D tex;"
                                      b"void main(){gl_FragColor=texture2D(tex,uv);}"))
    bind(gl, "glBindAttribLocation", None, U, U, S)(program, 0, b"pos")
    bind(gl, "glLinkProgram", None, U)(program)
    result = I()
    bind(gl, "glGetProgramiv", None, U, U, C.POINTER(I))(program, 0x8b82, C.byref(result))
    check(result.value, "program link")
    bind(gl, "glUseProgram", None, U)(program)
    location = bind(gl, "glGetUniformLocation", I, U, S)(program, b"tex")
    bind(gl, "glUniform1i", None, I, I)(location, 0)
    buffer = U()
    bind(gl, "glGenBuffers", None, I, C.POINTER(U))(1, C.byref(buffer))
    bind(gl, "glBindBuffer", None, U, U)(0x8892, buffer)
    vertices = (C.c_float * 8)(-1, -1, 1, -1, -1, 1, 1, 1)
    bind(gl, "glBufferData", None, U, C.c_ssize_t, P, U)(
        0x8892, C.sizeof(vertices), C.cast(vertices, P), 0x88e4)
    bind(gl, "glEnableVertexAttribArray", None, U)(0)
    bind(gl, "glVertexAttribPointer", None, U, I, U, C.c_ubyte, I, P)(0, 2, 0x1406, 0, 0, None)
    tex = U()
    bind(gl, "glGenTextures", None, I, C.POINTER(U))(1, C.byref(tex))
    bind(gl, "glBindTexture", None, U, U)(0x0de1, tex)
    parameter = bind(gl, "glTexParameteri", None, U, U, I)
    for name in (0x2800, 0x2801):
        parameter(0x0de1, name, 0x2600)
    for name in (0x2802, 0x2803):
        parameter(0x0de1, name, 0x812f)
    bind(gl, "glDisable", None, U)(0x0bd0)  # Dither off / Без дизеринга.
    bind(gl, "glViewport", None, I, I, I, I)(0, 0, SIDE, SIDE)


# EN: Compare wire decompression on CPU and GLES3. On difference print
# first mismatch and original wire block to reproduce it.
# RU: Сравнить распаковку CPU и GLES3; при отличии вывести пиксель и блок.
def compare(gl, decode, wire, alpha):
    source = C.create_string_buffer(wire)
    level = Level(None, None, None, C.cast(source, P), SIDE, SIDE)
    n = SIDE * SIDE * 4
    cpu = (C.c_ubyte * n)()
    gpu = (C.c_ubyte * n)()
    check(decode(C.byref(level), 5 if alpha else 3, cpu) == 0, "C decoder")
    image = bind(gl, "glCompressedTexImage2D", None, U, I, U, I, I, I, I, P)
    image(0x0de1, 0, 0x9278 if alpha else 0x9274, SIDE, SIDE, 0, len(wire), C.cast(source, P))
    error = bind(gl, "glGetError", U)
    check(not error(), "ETC2 upload")
    bind(gl, "glDrawArrays", None, U, I, I)(5, 0, 4)
    bind(gl, "glReadPixels", None, I, I, I, I, U, U, P)(0, 0, SIDE, SIDE, 0x1908, 0x1401, gpu)
    check(not error(), "GL draw/read")
    a, b = bytes(cpu), bytes(gpu)
    if a != b:
        i = next(i for i in range(n) if a[i] != b[i]) // 4
        x, y = i % SIDE, i // SIDE
        size = 16 if alpha else 8
        offset = ((y // 4) * (SIDE // 4) + x // 4) * size
        raise RuntimeError("mismatch at %d,%d wire=%s CPU=%s GL=%s" %
                           (x, y, wire[offset:offset+size].hex(),
                            tuple(a[4*i:4*i+4]), tuple(b[4*i:4*i+4])))


# EN: Create surfaceless software EGL ES3 context with RGBA8 and compare.
# RU: Создать программный контекст EGL ES3 без окна RGBA8 и сравнить.
def verify(path):
    os.environ["EGL_PLATFORM"] = "surfaceless"
    os.environ["LIBGL_ALWAYS_SOFTWARE"] = "1"
    egl = C.CDLL("libEGL.so.1")
    gl = C.CDLL("libGLESv2.so.2")
    decode = bind(C.CDLL(path), "fvm_atf_decode_etc2", I, C.POINTER(Level), I, P)
    display = bind(egl, "eglGetDisplay", P, P)(None)
    major, minor = I(), I()
    if not display or not bind(egl, "eglInitialize", U, P, C.POINTER(I), C.POINTER(I))(
            display, C.byref(major), C.byref(minor)):
        return 77
    surface, context = None, None
    current = bind(egl, "eglMakeCurrent", U, P, P, P, P)
    try:
        check(bind(egl, "eglBindAPI", U, U)(0x30a0), "eglBindAPI")
        attrs = (I * 13)(0x3033, 1, 0x3040, 0x40, 0x3024, 8, 0x3023, 8,
                         0x3022, 8, 0x3021, 8, 0x3038)
        config, count = P(), I()
        choose = bind(egl, "eglChooseConfig", U, P, C.POINTER(I), C.POINTER(P), I, C.POINTER(I))
        if not choose(display, attrs, C.byref(config), 1, C.byref(count)) or not count.value:
            print("SKIP: no RGBA8 ES3 pbuffer configuration")
            return 77
        surface = bind(egl, "eglCreatePbufferSurface", P, P, P, C.POINTER(I))(
            display, config, (I * 5)(0x3057, SIDE, 0x3056, SIDE, 0x3038))
        context = bind(egl, "eglCreateContext", P, P, P, P, C.POINTER(I))(
            display, config, None, (I * 3)(0x3098, 3, 0x3038))
        check(surface and context and current(display, surface, surface, context), "ES3 context")
        print("Renderer:", bind(gl, "glGetString", S, U)(0x1f01).decode())
        prepare(gl)
        total = 0
        modes = [0] * 5
        for alpha in (False, True):
            for seed in range(4):
                wire, counts = fixture(seed + 401, alpha)
                compare(gl, decode, wire, alpha)
                modes = [a + b for a, b in zip(modes, counts)]
                total += SIDE * SIDE
        check(all(modes), "all RGB modes exercised")
        print("ETC2/EAC: %d exact RGBA pixels; mode blocks %s" % (total, modes))
        return 0
    finally:
        current(display, None, None, None)
        if context:
            bind(egl, "eglDestroyContext", U, P, P)(display, context)
        if surface:
            bind(egl, "eglDestroySurface", U, P, P)(display, surface)
        bind(egl, "eglTerminate", U, P)(display)


if __name__ == "__main__":
    try:
        if len(sys.argv) != 2:
            raise RuntimeError("usage: graphics_atf_etc2_mesa.py /path/to/libetc2.so")
        sys.exit(verify(sys.argv[1]))
    except OSError as error:
        print("SKIP: driver or decoder unavailable:", error)
        sys.exit(77)
    except RuntimeError as error:
        print("FAIL:", error, file=sys.stderr)
        sys.exit(1)
