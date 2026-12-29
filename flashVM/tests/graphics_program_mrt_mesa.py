# Copyright (c) 2026 bhgv
# EN: Optional independent four-attachment framebuffer regression.
# RU: Необязательная независимая проверка четырёх целей кадра.
import ctypes as C


# EN: Draw one triangle into four RGBA8 attachments, read each independently.
# RU: Отрисовать один треугольник в четыре цели RGBA8, прочитать каждую отдельно.
def mrt_pixels(gl, program, es, library, egl, bind, check):
    i, u, p = C.c_int, C.c_uint, C.c_void_p
    pu = C.POINTER(u)
    gen = bind(library, "glGenFramebuffers", None, i, pu)
    select = bind(library, "glBindFramebuffer", None, u, u)
    attach = bind(library, "glFramebufferTexture2D", None, u, u, u, u, i)
    status = bind(library, "glCheckFramebufferStatus", u, u)
    delete = bind(library, "glDeleteFramebuffers", None, i, pu)
    if es:
        address = bind(egl, "eglGetProcAddress", p, C.c_char_p)(b"glDrawBuffersEXT")
        check(address, "EXT_draw_buffers function")
        draw_buffers = C.CFUNCTYPE(None, i, pu)(address)
    else:
        draw_buffers = bind(library, "glDrawBuffers", None, i, pu)
    maximum = i()
    for cap in (0x8824, 0x8CDF):
        gl.integer(cap, C.byref(maximum))
        check(maximum.value >= 4, "four color attachments")
    frames, textures = (u * 2)(), (u * 4)()
    attachments = (u * 4)(0x8CE0, 0x8CE1, 0x8CE2, 0x8CE3)
    gen(2, frames)
    gl.gen_textures(4, textures)
    try:
        select(0x8D40, frames[0])
        for slot in range(4):
            gl.bind_texture(0x0DE1, textures[slot])
            for parameter, value in ((0x2800, 0x2600), (0x2801, 0x2600),
                                     (0x2802, 0x812F), (0x2803, 0x812F)):
                gl.tex_parameter(0x0DE1, parameter, value)
            gl.tex_image(0x0DE1, 0, 0x1908, 4, 4, 0, 0x1908, 0x1401, None)
            attach(0x8D40, attachments[slot], 0x0DE1, textures[slot], 0)
        draw_buffers(4, attachments)
        check(status(0x8D40) == 0x8CD5, "MRT framebuffer")
        gl.viewport(0, 0, 4, 4)
        gl.disable(0x0BD0)
        for row, value in enumerate(((1, 0, 0, 1), (0, 1, 0, 0),
                                     (0, 0, 1, 1), (1, 1, 0, 1),
                                     (1.25, 0, 0, 0))):
            uniform = gl.uniform(program, f"fvm_fc{row}".encode())
            check(uniform >= 0, "MRT uniform")
            gl.uniform4f(uniform, *value)
        attr = gl.attrib(program, b"fvm_va0")
        check(attr >= 0, "MRT vertex attribute")
        vertices = (C.c_float * 12)(-1, -1, 0, 1, 3, -1, 0, 1, -1, 3, 0, 1)
        gl.enable_attrib(attr)
        gl.attrib_pointer(attr, 4, 0x1406, 0, 0, C.cast(vertices, p))
        gl.draw(0x0004, 0, 3)
        gl.finish()
        select(0x8D40, frames[1])
        for slot, expected in enumerate(((255, 0, 0, 255), (0, 255, 0, 255),
                                         (0, 0, 255, 255), (255, 255, 0, 255))):
            attach(0x8D40, 0x8CE0, 0x0DE1, textures[slot], 0)
            draw_buffers(1, attachments)
            check(status(0x8D40) == 0x8CD5, "readback framebuffer")
            pixels = (C.c_ubyte * 64)()
            gl.read(0, 0, 4, 4, 0x1908, 0x1401, pixels)
            check(gl.error() == 0 and tuple(pixels) == expected * 16,
                  f"MRT attachment {slot}: {tuple(pixels)}")
    finally:
        select(0x8D40, 0)
        delete(2, frames)
        gl.delete_textures(4, textures)
    print(f"{'ESSL100' if es else 'GLSL120'} AGAL2 MRT four attachments, 64 pixels: PASS")
