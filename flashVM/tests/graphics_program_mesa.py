#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
# EN: Optional host-only independent EGL/Mesa compiler and pixel test.
# RU: Необязательная независимая проверка компилятора EGL/Mesa и пикселя.
# No runtime dependency; generated shader paths are supplied by the C test.
import ctypes as C
import os
import sys
from pathlib import Path


# EN: Bind a counted ctypes interface without accessing a developer SDK.
# RU: Связать ctypes-интерфейс без установленного SDK.
def bind(lib, name, result, *args):
    func = getattr(lib, name)
    func.restype = result
    func.argtypes = args
    return func


# EN: Report errors explicitly, including release-mode Python.
# RU: Явно сообщить ошибку даже в оптимизированном Python.
def check(ok, message):
    if not ok:
        raise RuntimeError(message)


# EN: Compile a generated shader and report the independent compiler log.
# RU: Скомпилировать сгенерированный шейдер и сообщить журнал компилятора.
def compile_shader(gl, kind, path):
    shader = gl.create_shader(kind)
    source = C.c_char_p(Path(path).read_bytes())
    gl.shader_source(shader, 1, C.byref(source), None)
    gl.compile_shader(shader)
    status = C.c_int()
    gl.shader_iv(shader, 0x8B81, C.byref(status))
    log = C.create_string_buffer(8192)
    if not status.value:
        gl.shader_log(shader, len(log), None, log)
        raise RuntimeError(f"{path}: {log.value.decode(errors='replace')}")
    return shader


# EN: Set up independent GL calls using the exact ABI types.
# RU: Настроить независимые вызовы GL с точными типами ABI.
class GL:
    # EN: Copy function references from an already loaded library.
    # RU: Скопировать ссылки на функции загруженной библиотеки.
    def __init__(self, library):
        u, i, f, p = C.c_uint, C.c_int, C.c_float, C.c_void_p
        pi = C.POINTER(i)
        self.create_shader = bind(library, "glCreateShader", u, u)
        self.shader_source = bind(library, "glShaderSource", None, u, i, C.POINTER(C.c_char_p), pi)
        self.compile_shader = bind(library, "glCompileShader", None, u)
        self.shader_iv = bind(library, "glGetShaderiv", None, u, u, pi)
        self.shader_log = bind(library, "glGetShaderInfoLog", None, u, i, pi, p)
        self.create_program = bind(library, "glCreateProgram", u)
        self.attach = bind(library, "glAttachShader", None, u, u)
        self.link = bind(library, "glLinkProgram", None, u)
        self.program_iv = bind(library, "glGetProgramiv", None, u, u, pi)
        self.program_log = bind(library, "glGetProgramInfoLog", None, u, i, pi, p)
        self.use = bind(library, "glUseProgram", None, u)
        self.attrib = bind(library, "glGetAttribLocation", i, u, C.c_char_p)
        self.uniform = bind(library, "glGetUniformLocation", i, u, C.c_char_p)
        self.uniform4f = bind(library, "glUniform4f", None, i, f, f, f, f)
        self.uniform1i = bind(library, "glUniform1i", None, i, i)
        self.gen_textures = bind(library, "glGenTextures", None, i, C.POINTER(u))
        self.bind_texture = bind(library, "glBindTexture", None, u, u)
        self.active_texture = bind(library, "glActiveTexture", None, u)
        self.integer = bind(library, "glGetIntegerv", None, u, pi)
        self.tex_parameter = bind(library, "glTexParameteri", None, u, u, i)
        self.tex_image = bind(library, "glTexImage2D", None, u, i, i, i, i, i, u, u, p)
        self.delete_textures = bind(library, "glDeleteTextures", None, i, C.POINTER(u))
        self.enable_attrib = bind(library, "glEnableVertexAttribArray", None, u)
        self.attrib_pointer = bind(library, "glVertexAttribPointer", None, u, i, u, C.c_ubyte, i, p)
        self.viewport = bind(library, "glViewport", None, i, i, i, i)
        self.enable = bind(library, "glEnable", None, u)
        self.disable = bind(library, "glDisable", None, u)
        self.depth_func = bind(library, "glDepthFunc", None, u)
        self.clear_color = bind(library, "glClearColor", None, f, f, f, f)
        self.clear = bind(library, "glClear", None, u)
        self.draw = bind(library, "glDrawArrays", None, u, i, i)
        self.finish = bind(library, "glFinish", None)
        self.read = bind(library, "glReadPixels", None, i, i, i, i, u, u, p)
        self.delete_shader = bind(library, "glDeleteShader", None, u)
        self.delete_program = bind(library, "glDeleteProgram", None, u)
        self.string = bind(library, "glGetString", C.c_char_p, u)
        self.error = bind(library, "glGetError", u)


# EN: Independently draw the divergent fragment flow fixture in all 16 pixels.
# RU: Независимо отрисовать расхождение fragment во всех 16 пикселях.
def flow_pixels(gl, program, es):
    attr = gl.attrib(program, b"fvm_va0")
    check(attr >= 0, "flow position")
    for row, value in enumerate(((0,0,0,0), (1,0,0,1), (0,1,0,1))):
        location = gl.uniform(program, f"fvm_fc{row}".encode())
        check(location >= 0, "flow constant")
        gl.uniform4f(location, *value)
    vertices = (C.c_float * 12)(-1,-1,0,1,3,-1,0,1,-1,3,0,1)
    gl.viewport(0,0,4,4)
    gl.disable(0x0BD0)
    gl.enable_attrib(attr)
    gl.attrib_pointer(attr,4,0x1406,0,0,C.cast(vertices,C.c_void_p))
    gl.draw(0x0004,0,3)
    gl.finish()
    pixels = (C.c_ubyte * 64)()
    gl.read(0,0,4,4,0x1908,0x1401,pixels)
    expected = ((255,0,0,255)*2 + (0,255,0,255)*2)*4
    check(gl.error() == 0 and tuple(pixels) == expected, "divergent fragment pixels")
    print(f"{'ESSL100' if es else 'GLSL120'} AGAL2 divergent fragment 16 pixels: PASS")


# EN: Bind each of 16 real texture units, then match the CPU sum pixel-for-pixel.
# RU: Привязать 16 настоящих текстурных блоков и сравнить сумму с CPU.
def sampler_pixels(gl, program, es):
    attr = gl.attrib(program, b"fvm_va0")
    uniform = gl.uniform(program, b"fvm_vc0")
    check(attr >= 0 and uniform >= 0, "sampler fixture registers")
    textures = (C.c_uint * 16)()
    gl.gen_textures(16, textures)
    for slot in range(16):
        location = gl.uniform(program, f"fvm_fs{slot}".encode())
        check(location >= 0, f"active sampler {slot}")
        gl.active_texture(0x84C0 + slot)
        gl.bind_texture(0x0DE1, textures[slot])
        for parameter, value in ((0x2800,0x2600), (0x2801,0x2600),
                                 (0x2802,0x812F), (0x2803,0x812F)):
            gl.tex_parameter(0x0DE1, parameter, value)
        texel = (C.c_ubyte * 4)(slot+1, 16-slot, 2*(slot%2), 255 if slot==15 else 0)
        gl.tex_image(0x0DE1,0,0x1908,1,1,0,0x1908,0x1401,texel)
        gl.uniform1i(location, slot)
    vertices = (C.c_float * 12)(-1,-1,0,1,3,-1,0,1,-1,3,0,1)
    gl.uniform4f(uniform,0.5,0.5,0,0)
    gl.viewport(0,0,4,4)
    gl.disable(0x0BD0)
    gl.enable_attrib(attr)
    gl.attrib_pointer(attr,4,0x1406,0,0,C.cast(vertices,C.c_void_p))
    gl.draw(0x0004,0,3)
    gl.finish()
    pixels = (C.c_ubyte * 64)()
    gl.read(0,0,4,4,0x1908,0x1401,pixels)
    check(gl.error() == 0 and tuple(pixels) == (136,136,16,255)*16, f"16 sampler pixels: {tuple(pixels)}")
    gl.delete_textures(16,textures)
    print(f"{'ESSL100' if es else 'GLSL120'} AGAL2 16 active samplers, 16 pixels: PASS")


# EN: Two non-mip textures in divergent control flow, exact CPU split.
# RU: Две текстуры без mip в расходящихся ветвях, точное сравнение с CPU.
def flow_texture_pixels(gl, program, es):
    attr = gl.attrib(program, b"fvm_va0")
    uniform = gl.uniform(program, b"fvm_fc0")
    check(attr >= 0 and uniform >= 0, "flow texture registers")
    textures = (C.c_uint * 2)()
    gl.gen_textures(2, textures)
    for unit, (slot, color) in enumerate(((8,(255,0,0,255)), (15,(0,255,0,255)))):
        location = gl.uniform(program, f"fvm_fs{slot}".encode())
        check(location >= 0, f"flow sampler {slot}")
        gl.active_texture(0x84C0 + unit)
        gl.bind_texture(0x0DE1, textures[unit])
        for parameter, value in ((0x2800,0x2600),(0x2801,0x2600),
                                 (0x2802,0x812F),(0x2803,0x812F)):
            gl.tex_parameter(0x0DE1, parameter, value)
        texel = (C.c_ubyte * 4)(*color)
        gl.tex_image(0x0DE1,0,0x1908,1,1,0,0x1908,0x1401,texel)
        gl.uniform1i(location,unit)
    gl.uniform4f(uniform,0,0,0,0)
    vertices = (C.c_float * 12)(-1,-1,0,1,3,-1,0,1,-1,3,0,1)
    gl.viewport(0,0,4,4)
    gl.disable(0x0BD0)
    gl.enable_attrib(attr)
    gl.attrib_pointer(attr,4,0x1406,0,0,C.cast(vertices,C.c_void_p))
    gl.draw(0x0004,0,3)
    gl.finish()
    pixels = (C.c_ubyte * 64)()
    gl.read(0,0,4,4,0x1908,0x1401,pixels)
    expected = ((255,0,0,255)*2 + (0,255,0,255)*2)*4
    check(gl.error() == 0 and tuple(pixels)==expected, f"divergent tex pixels {tuple(pixels)}")
    gl.delete_textures(2,textures)
    print(f"{'ESSL100' if es else 'GLSL120'} AGAL2 divergent TEX 16 pixels: PASS")


# EN: Create one surfaceless pbuffer and test an independently compiled pair.
# RU: Создать один surfaceless pbuffer и проверить независимо скомпилированную пару.
def derivative_pixels(gl, program, es, mip=False, kill=False):
    # EN: Match CPU squared varying coordinates; GL readback is bottom-up.
    # RU: Квадраты координат как на CPU; GL readback снизу вверх.
    attr = gl.attrib(program, b"fvm_va0")
    uniform = gl.uniform(program, b"fvm_fc0")
    check(attr >= 0 and uniform >= 0, "derivative registers")
    vertices = (C.c_float * 12)(-1, -1, 0, 1, 3, -1, 0, 1, -1, 3, 0, 1)
    gl.uniform4f(uniform, 0.5, 0.5, 0.0, 1.0)
    threshold = gl.uniform(program, b"fvm_fc1")
    if threshold >= 0:
        gl.uniform4f(threshold, -0.5, 0.0, 0.0, 0.0)
    sampler = gl.uniform(program, b"fvm_fs15")
    texture = C.c_uint()
    if sampler >= 0:
        gl.gen_textures(1, C.byref(texture))
        gl.bind_texture(0x0DE1, texture)
        for parameter, setting in ((0x2800,0x2600), (0x2801,0x2700 if mip else 0x2600),
                                   (0x2802,0x812F), (0x2803,0x812F)):
            gl.tex_parameter(0x0DE1, parameter, setting)
        raw = [value for y in range(4) for x in range(4)
               for value in (255 if x in (0,3) else 0, 255 if y in (0,3) else 0, 0, 255)]
        pixels = (C.c_ubyte * 64)(*raw)
        if mip:
            for level, size in ((0,8), (2,2), (3,1)):
                empty = (C.c_ubyte * (size*size*4))()
                gl.tex_image(0x0DE1, level, 0x1908, size, size, 0, 0x1908, 0x1401, empty)
        gl.tex_image(0x0DE1, 1 if mip else 0, 0x1908, 4, 4, 0, 0x1908, 0x1401, pixels)
        gl.uniform1i(sampler, 0)
    gl.viewport(0, 0, 4, 4)
    gl.disable(0x0BD0)
    gl.clear_color(0.0, 0.0, 0.0, 0.0)
    gl.clear(0x4000)
    gl.enable_attrib(attr)
    gl.attrib_pointer(attr, 4, 0x1406, 0, 0, C.cast(vertices, C.c_void_p))
    gl.draw(0x0004, 0, 3)
    gl.finish()
    pixels = (C.c_ubyte * 64)()
    gl.read(0, 0, 4, 4, 0x1908, 0x1401, pixels)
    for y in range(4):
        for x in range(4):
            i = (4*y+x)*4
            expected = (0,0,0,0) if kill and x == 0 else (0 if x < 2 else 255, 0 if y < 2 else 255, 0, 255)
            check(tuple(pixels[i:i+4]) == expected, f"derivative {x},{y}: {tuple(pixels[i:i+4])}")
    check(gl.error() == 0, "derivative GL error")
    if sampler >= 0:
        gl.delete_textures(1, C.byref(texture))
    print(f"{'ESSL100' if es else 'GLSL120'} AGAL2 {'mip TEX' if mip else 'TEX' if sampler >= 0 else 'KIL' if kill else 'flow' if threshold >= 0 else 'ALU'} derivatives all 16 pixels: PASS")


# EN: Actual depth test must use od, not the interpolated position z.
# RU: Проверка глубины использует od, а не интерполированную z.
def fragment_depth_pixels(gl, program, es, library):
    attr = gl.attrib(program, b"fvm_va0")
    c0 = gl.uniform(program, b"fvm_fc0")
    c1 = gl.uniform(program, b"fvm_fc1")
    check(attr >= 0 and c0 >= 0 and c1 >= 0, "depth registers")
    vertices = (C.c_float * 12)(-1, -1, .75, 1, 3, -1, .75, 1, -1, 3, .75, 1)
    gl.uniform4f(c0, 1, 0, 0, 1)
    gl.uniform4f(c1, .25, .9, 0, 0)
    gl.viewport(0, 0, 4, 4)
    gl.disable(0x0BD0)
    gl.enable(0x0B71)
    gl.depth_func(0x0201)
    gl.clear_color(0, 0, 1, 1)
    clear_depth = bind(library, "glClearDepthf" if es else "glClearDepth", None,
                       C.c_float if es else C.c_double)
    gl.enable_attrib(attr)
    gl.attrib_pointer(attr, 4, 0x1406, 0, 0, C.cast(vertices, C.c_void_p))
    for value in (0.5, 0.8):
        clear_depth(value)
        gl.clear(0x4100)
        gl.draw(0x0004, 0, 3)
        gl.finish()
        pixels = (C.c_ubyte * 64)()
        gl.read(0, 0, 4, 4, 0x1908, 0x1401, pixels)
        for y in range(4):
            for x in range(4):
                i = 4*(4*y+x)
                expected = (255,0,0,255) if x < 2 else (0,0,255,255)
                check(tuple(pixels[i:i+4]) == expected, f"od {x},{y}: {tuple(pixels[i:i+4])}")
    check(gl.error() == 0, "fragment depth GL error")
    print(f"{'ESSL100' if es else 'GLSL120'} AGAL2 fragment depth 32 pixels: PASS")


def render(es, vertex, fragment, all_ops, relative=False, extended_fc=False, flow=False, samplers=False, flow_texture=False, derivatives=False, derivative_mip=False, derivative_kill=False, fragment_depth=False, fragment_mrt=False, converged_mip=False, half_texture=False, half_target=False):
    p, i, u = C.c_void_p, C.c_int, C.c_uint
    pi = C.POINTER(i)
    egl = C.CDLL("libEGL.so.1")
    get_display = bind(egl, "eglGetDisplay", p, p)
    initialize = bind(egl, "eglInitialize", u, p, pi, pi)
    choose = bind(egl, "eglChooseConfig", u, p, pi, C.POINTER(p), i, pi)
    bind_api = bind(egl, "eglBindAPI", u, u)
    surface_new = bind(egl, "eglCreatePbufferSurface", p, p, p, pi)
    context_new = bind(egl, "eglCreateContext", p, p, p, p, pi)
    make_current = bind(egl, "eglMakeCurrent", u, p, p, p, p)
    destroy_context = bind(egl, "eglDestroyContext", u, p, p)
    destroy_surface = bind(egl, "eglDestroySurface", u, p, p)
    terminate = bind(egl, "eglTerminate", u, p)
    display = get_display(None)
    major, minor = i(), i()
    check(display and initialize(display, C.byref(major), C.byref(minor)), "eglInitialize")
    surface = context = None
    try:
        # EN: RGBA8 pbuffer and desktop OpenGL or ES2 renderable config.
        # RU: RGBA8 pbuffer с конфигурацией OpenGL или ES2.
        values = [0x3033, 1, 0x3040, 4 if es else 8, 0x3024, 8,
                  0x3023, 8, 0x3022, 8, 0x3021, 8]
        if fragment_depth:
            values.extend((0x3025, 24))  # EGL_DEPTH_SIZE
        values.append(0x3038)
        fields = (i * len(values))(*values)
        config, count = p(), i()
        check(choose(display, fields, C.byref(config), 1, C.byref(count)) and count.value, "eglChooseConfig")
        check(bind_api(0x30A0 if es else 0x30A2), "eglBindAPI")
        surface = surface_new(display, config, (i * 5)(0x3057, 4, 0x3056, 4, 0x3038))
        check(surface, "eglCreatePbufferSurface")
        attrib = (i * 3)(0x3098, 2, 0x3038) if es else (i * 1)(0x3038)
        context = context_new(display, config, None, attrib)
        check(context and make_current(display, surface, surface, context), "eglMakeCurrent")
        library = C.CDLL("libGLESv2.so.2" if es else "libGL.so.1")
        gl = GL(library)
        if samplers:
            units = i()
            gl.integer(0x8872, C.byref(units))
            if units.value < 16:
                print(f"{'ESSL100' if es else 'GLSL120'} 16 samplers: SKIP (only {units.value} fragment units)")
                return
        vs = compile_shader(gl, 0x8B31, vertex)
        fs = compile_shader(gl, 0x8B30, fragment)
        corpus = compile_shader(gl, 0x8B30, all_ops)
        print(f"{'ESSL100' if es else 'GLSL120'} all direct expressions: PASS")
        program = gl.create_program()
        gl.attach(program, vs)
        gl.attach(program, fs)
        gl.link(program)
        status = i()
        gl.program_iv(program, 0x8B82, C.byref(status))
        if not status.value:
            log = C.create_string_buffer(8192)
            gl.program_log(program, len(log), None, log)
            raise RuntimeError(log.value.decode(errors="replace"))
        gl.use(program)
        if flow or samplers or flow_texture or derivatives or fragment_depth or fragment_mrt or converged_mip or half_texture or half_target:
            if flow:
                flow_pixels(gl, program, es)
            elif samplers:
                sampler_pixels(gl, program, es)
            elif flow_texture:
                flow_texture_pixels(gl, program, es)
            elif half_target:
                from graphics_texture_half_draw_mesa import half_target_pixels
                half_target_pixels(gl, program, library, check)
            elif half_texture:
                from graphics_texture_half_mesa import half_pixels
                half_pixels(gl, program, es, check)
            elif converged_mip:
                from graphics_program_flow_mip_mesa import flow_mip_pixels
                flow_mip_pixels(gl, program, es, check)
            elif fragment_mrt:
                from graphics_program_mrt_mesa import mrt_pixels
                mrt_pixels(gl, program, es, library, egl, bind, check)
            elif fragment_depth:
                fragment_depth_pixels(gl, program, es, library)
            else:
                derivative_pixels(gl, program, es, derivative_mip, derivative_kill)
            gl.delete_program(program)
            for shader in (vs, fs, corpus):
                gl.delete_shader(shader)
            return
        attr = gl.attrib(program, b"fvm_va0")
        uniform = gl.uniform(program, b"fvm_vc[0]" if relative else b"fvm_vc0")
        sampler = gl.uniform(program, b"fvm_fs0")
        check(attr >= 0 and uniform >= 0 and sampler >= 0, "linked register names")
        # EN: Match CPU byte order and nearest/clamp/no-mip state; each texel distinct.
        # RU: Порядок байтов и nearest/clamp/no-mip как CPU; все тексели различны.
        texture = u()
        gl.gen_textures(1, C.byref(texture))
        gl.bind_texture(0x0DE1, texture)
        for parameter, value in ((0x2800,0x2600), (0x2801,0x2600),
                                 (0x2802,0x812F), (0x2803,0x812F)):
            gl.tex_parameter(0x0DE1, parameter, value)
        texels = (C.c_ubyte * 16)(17,19,23,255,64,96,128,255,31,37,41,255,43,47,53,255)
        gl.tex_image(0x0DE1, 0, 0x1908, 2, 2, 0, 0x1908, 0x1401, texels)
        gl.uniform1i(sampler, 0)
        vertices = (C.c_float * 12)(-1, -1, 0, 1, 3, -1, 0, 1, -1, 3, 0, 1)
        gl.uniform4f(uniform, 0.75, 0.25, 0.0, 1.0)
        if relative:
            base = 246 if extended_fc else 4
            if extended_fc:
                location = gl.uniform(program, b"fvm_vc[245]")
                check(location >= 0, "extended vertex index constant")
                gl.uniform4f(location, 0.0, 0.0, 0.0, 246.0)
            for row in range(4):
                location = gl.uniform(program, f"fvm_vc[{base + row}]".encode())
                check(location >= 0, "relative matrix uniform")
                gl.uniform4f(location, *(float(col == row) for col in range(4)))
        if extended_fc:
            location = gl.uniform(program, b"fvm_fc63")
            check(location >= 0, "extended fragment constant")
            gl.uniform4f(location, -0.5, 0.0, 0.0, 0.0)
        gl.viewport(0, 0, 4, 4)
        gl.disable(0x0BD0)  # Dither / Дизеринг.
        gl.enable_attrib(attr)
        gl.attrib_pointer(attr, 4, 0x1406, 0, 0, C.cast(vertices, p))
        gl.draw(0x0004, 0, 3)
        gl.finish()
        pixel = (C.c_ubyte * 4)()
        gl.read(1, 1, 1, 1, 0x1908, 0x1401, pixel)
        expected = (17, 19, 23, 255) if extended_fc else (64, 96, 128, 255)
        check(gl.error() == 0 and tuple(pixel) == expected, f"RGBA {tuple(pixel)}")
        print(f"{'ESSL100' if es else 'GLSL120'} {'relative' if relative else 'direct'} RGBA {tuple(pixel)}: PASS; "
              f"{gl.string(0x1F01).decode()} / {gl.string(0x1F02).decode()}")
        if extended_fc:
            # EN/RU: Change only condition / Изменить только условие.
            location = gl.uniform(program, b"fvm_vc[245]")
            gl.uniform4f(location, 247.0, 0.0, 0.0, 246.0)
            gl.draw(0x0004, 0, 3)
            gl.finish()
            gl.read(1, 1, 1, 1, 0x1908, 0x1401, pixel)
            check(gl.error() == 0 and tuple(pixel) == (64,96,128,255),
                  f"AGAL2 else RGBA {tuple(pixel)}")
            print(f"{'ESSL100' if es else 'GLSL120'} AGAL2 else RGBA {tuple(pixel)}: PASS")
        gl.delete_textures(1, C.byref(texture))
        gl.delete_program(program)
        for shader in (vs, fs, corpus):
            gl.delete_shader(shader)
    finally:
        make_current(display, None, None, None)
        if context:
            destroy_context(display, context)
        if surface:
            destroy_surface(display, surface)
        terminate(display)


# EN: Require explicit fixture paths; force Mesa software/surfaceless only here.
# RU: Требовать пути тестовых шейдеров; программная Mesa только для этого теста.
def main():
    if len(sys.argv) not in (7, 9, 13, 17, 21, 25, 29, 33, 37, 41, 45, 49, 53, 57):
        raise SystemExit("usage: graphics_program_mesa.py v120 f120 all120 v100 f100 all100 [rel120 rel100 [agal2v120 agal2f120 agal2v100 agal2f100 [flowv120 flowf120 flowv100 flowf100 [varyv120 varyf120 varyv100 varyf100 [samplerv120 samplerf120 samplerv100 samplerf100 [flowtexv120 flowtexf120 flowtexv100 flowtexf100 [derivv120 derivf120 derivv100 derivf100 [derivtexv120 derivtexf120 derivtexv100 derivtexf100 [derivmipv120 derivmipf120 derivmipv100 derivmipf100 [derivflowv120 derivflowf120 derivflowv100 derivflowf100 [derivkillv120 derivkillf120 derivkillv100 derivkillf100 [depthv120 depthf120 depthv100 depthf100 [mrtv120 mrtf120 mrtv100 mrtf100]]]]]]]]]]]]]")
    os.environ["EGL_PLATFORM"] = "surfaceless"
    os.environ["LIBGL_ALWAYS_SOFTWARE"] = "1"
    render(False, *sys.argv[1:4])
    render(True, *sys.argv[4:7])
    if len(sys.argv) >= 9:
        render(False, sys.argv[7], sys.argv[2], sys.argv[3], relative=True)
        render(True, sys.argv[8], sys.argv[5], sys.argv[6], relative=True)
    if len(sys.argv) >= 13:
        render(False, sys.argv[9], sys.argv[10], sys.argv[3], relative=True, extended_fc=True)
        render(True, sys.argv[11], sys.argv[12], sys.argv[6], relative=True, extended_fc=True)
    if len(sys.argv) >= 17:
        render(False, sys.argv[13], sys.argv[14], sys.argv[3], flow=True)
        render(True, sys.argv[15], sys.argv[16], sys.argv[6], flow=True)
    if len(sys.argv) >= 21:
        render(False, sys.argv[17], sys.argv[18], sys.argv[3], flow=True)
        render(True, sys.argv[19], sys.argv[20], sys.argv[6], flow=True)
    if len(sys.argv) >= 25:
        render(False, sys.argv[21], sys.argv[22], sys.argv[3], samplers=True)
        render(True, sys.argv[23], sys.argv[24], sys.argv[6], samplers=True)
    if len(sys.argv) >= 29:
        render(False, sys.argv[25], sys.argv[26], sys.argv[3], flow_texture=True)
        render(True, sys.argv[27], sys.argv[28], sys.argv[6], flow_texture=True)

    if len(sys.argv) >= 33:
        render(False, sys.argv[29], sys.argv[30], sys.argv[3], derivatives=True)
        render(True, sys.argv[31], sys.argv[32], sys.argv[6], derivatives=True)

    if len(sys.argv) >= 37:
        render(False, sys.argv[33], sys.argv[34], sys.argv[3], derivatives=True)
        render(True, sys.argv[35], sys.argv[36], sys.argv[6], derivatives=True)

    if len(sys.argv) >= 41:
        render(False, sys.argv[37], sys.argv[38], sys.argv[3], derivatives=True, derivative_mip=True)
        render(True, sys.argv[39], sys.argv[40], sys.argv[6], derivatives=True, derivative_mip=True)

    if len(sys.argv) >= 45:
        render(False, sys.argv[41], sys.argv[42], sys.argv[3], derivatives=True)
        render(True, sys.argv[43], sys.argv[44], sys.argv[6], derivatives=True)

    if len(sys.argv) >= 49:
        render(False, sys.argv[45], sys.argv[46], sys.argv[3], derivatives=True, derivative_kill=True)
        render(True, sys.argv[47], sys.argv[48], sys.argv[6], derivatives=True, derivative_kill=True)

    if len(sys.argv) >= 53:
        render(False, sys.argv[49], sys.argv[50], sys.argv[3], fragment_depth=True)
        render(True, sys.argv[51], sys.argv[52], sys.argv[6], fragment_depth=True)
    if len(sys.argv) == 57:
        render(False, sys.argv[53], sys.argv[54], sys.argv[3], fragment_mrt=True)
        render(True, sys.argv[55], sys.argv[56], sys.argv[6], fragment_mrt=True)


if __name__ == "__main__":
    main()
