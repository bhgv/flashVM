# Copyright (c) 2026 bhgv
# EN: Actual desktop GL mixed RGBA16F/RGBA8 FBO using exported AGAL2 GLSL.
# RU: Настоящий desktop GL FBO RGBA16F/RGBA8 с экспортированным AGAL2 GLSL.
import ctypes as C
import sys


# EN: Independent masked MRT pixel oracle with real half-float attachments.
# RU: Независимый эталон MRT с маской и настоящими half-float целями.
def half_target_pixels(gl, program, library, check):
    from graphics_program_mesa import bind
    u, i = C.c_uint, C.c_int
    gen = bind(library, "glGenFramebuffers", None, i, C.POINTER(u))
    delete = bind(library, "glDeleteFramebuffers", None, i, C.POINTER(u))
    frame = bind(library, "glBindFramebuffer", None, u, u)
    attach = bind(library, "glFramebufferTexture2D", None, u, u, u, u, i)
    status = bind(library, "glCheckFramebufferStatus", u, u)
    buffers = bind(library, "glDrawBuffers", None, i, C.POINTER(u))
    read_buffer = bind(library, "glReadBuffer", None, u)
    mask = bind(library, "glColorMask", None, C.c_ubyte, C.c_ubyte, C.c_ubyte, C.c_ubyte)
    fbo, textures = u(), (u * 3)()
    gen(1, C.byref(fbo))
    gl.gen_textures(3, textures)
    try:
        frame(0x8D40, fbo)
        for j in range(3):
            gl.bind_texture(0x0DE1, textures[j])
            gl.tex_parameter(0x0DE1, 0x2800, 0x2600)
            gl.tex_parameter(0x0DE1, 0x2801, 0x2600)
            if j == 1:
                raw = (C.c_ubyte * 64)(*((11, 21, 31, 41) * 16))
                gl.tex_image(0x0DE1, 0, 0x8058, 4, 4, 0, 0x1908, 0x1401, raw)
            else:
                raw = (C.c_ushort * 64)(*((0x8000, 0x3800, 1, 0x3c00) * 16))
                gl.tex_image(0x0DE1, 0, 0x881A, 4, 4, 0, 0x1908, 0x140B, raw)
            attach(0x8D40, 0x8CE0 + j, 0x0DE1, textures[j], 0)
        buffers(3, (u * 3)(0x8CE0, 0x8CE1, 0x8CE2))
        check(status(0x8D40) == 0x8CD5 and gl.error() == 0, "mixed half FBO")
        for j, value in enumerate(((-2, 1, -2**-25, 1), (.5, -1, 2, 1),
                                   (65504, 1, 1 + 2**-9, 1), (.25, 0, 0, 0))):
            loc = gl.uniform(program, f"fvm_fc{j}".encode())
            check(loc >= 0, "MRT constants")
            gl.uniform4f(loc, *value)
        attr = gl.attrib(program, b"fvm_va0")
        check(attr >= 0, "MRT position")
        vertices = (C.c_float * 12)(-1, -1, .75, 1, 3, -1, .75, 1, -1, 3, .75, 1)
        gl.viewport(0, 0, 4, 4)
        gl.disable(0x0BD0)
        gl.disable(0x0BE2)
        gl.disable(0x0B71)
        mask(1, 0, 1, 0)
        gl.enable_attrib(attr)
        gl.attrib_pointer(attr, 4, 0x1406, 0, 0, C.cast(vertices, C.c_void_p))
        gl.draw(0x0004, 0, 3)
        gl.finish()
        for j, expected in enumerate(((-2, .5, 0, 1), (128, 21, 255, 41),
                                      (65504, .5, 1 + 2**-9, 1))):
            read_buffer(0x8CE0 + j)
            pixels = ((C.c_ubyte if j == 1 else C.c_float) * 64)()
            gl.read(0, 0, 4, 4, 0x1908, 0x1401 if j == 1 else 0x1406, pixels)
            check(gl.error() == 0 and tuple(pixels) == expected * 16,
                  f"mixed half FBO slot {j}: {tuple(pixels[:4])}")
        print("GLSL120 mixed RGBA16F/RGBA8 FBO, 48 color pixels: PASS")
        # EN: GL conversion may choose either adjacent half word at a tie;
        # report rather than require the CPU's explicit nearest-even policy.
        # RU: При равенстве GL может выбрать соседнее слово; показать отличие
        # от заданного nearest-even CPU, не выдавая это за совпадение.
        gl.uniform4f(gl.uniform(program, b"fvm_fc2"), 65504, 1, 1 + 3*2**-11, 1)
        gl.draw(0x0004, 0, 3)
        gl.finish()
        pixels = (C.c_float * 64)()
        read_buffer(0x8CE2)
        gl.read(0, 0, 4, 4, 0x1908, 0x1406, pixels)
        tie = pixels[2]
        check(gl.error() == 0 and tie in (1 + 2**-10, 1 + 2**-9) and
              tuple(pixels) == (65504, .5, tie, 1) * 16, "half FBO midpoint")
        print(f"Mesa midpoint {tie}; CPU nearest-even {1 + 2**-9}")
        from graphics_half_blend_mesa import blend_pixels
        blend_pixels(gl, program, library, mask, read_buffer, check)
    finally:
        mask(1, 1, 1, 1)
        frame(0x8D40, 0)
        delete(1, C.byref(fbo))
        gl.delete_textures(3, textures)


# EN: Use exported native shader pair and independent desktop GL.
# RU: Использовать экспортированную пару и независимый desktop GL.
def main():
    from graphics_program_mesa import render
    if len(sys.argv) != 4:
        raise SystemExit("usage: graphics_texture_half_draw_mesa.py vertex fragment all_ops")
    render(False, *sys.argv[1:4], half_target=True)


if __name__ == "__main__":
    main()
