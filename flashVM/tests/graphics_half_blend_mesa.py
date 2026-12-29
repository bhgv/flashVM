# Copyright (c) 2026 bhgv
# EN: Independent RGBA16F blend factor oracle on an existing desktop FBO.
# RU: Независимая проверка коэффициентов RGBA16F на готовом desktop FBO.
import ctypes as C


# EN: Use the bound three-output program, textures and color mask callback.
# Initialize all attachments by drawing, then blend and read the first half slot.
# RU: Для текущей программы трёх выходов, текстур и callback маски каждый раз
# заполнить цели отрисовкой, затем смешать и прочитать первую half-цель.
def blend_pixels(gl, program, library, mask, read_buffer, check):
    from graphics_program_mesa import bind
    blend = bind(library, "glBlendFunc", None, C.c_uint, C.c_uint)
    factors = (0, 1, 0x300, 0x301, 0x302, 0x303, 0x306, 0x307, 0x304, 0x305)
    red = (0, 1, -2, 3, .25, .75, 1.5, -.5, .5, .5)
    green = (0, 1, 3, -2, .25, .75, -1, 2, .5, .5)
    alpha = (0, 1, .25, .75, .25, .75, .5, .5, .5, .5)
    fc = gl.uniform(program, b"fvm_fc0")
    pixels = (C.c_float * 64)()
    read_buffer(0x8CE0)
    for s, src in enumerate(factors):
        for d, dst in enumerate(factors):
            gl.disable(0x0BE2)
            mask(1, 1, 1, 1)
            gl.uniform4f(fc, 1.5, -1, .5, .5)
            gl.draw(0x0004, 0, 3)
            mask(1, 1, 0, 1)
            gl.enable(0x0BE2)
            blend(src, dst)
            gl.uniform4f(fc, -2, 3, 1, .25)
            gl.draw(0x0004, 0, 3)
            gl.read(0, 0, 4, 4, 0x1908, 0x1406, pixels)
            expected = (-2*red[s]+1.5*red[d], 3*green[s]-green[d], .5, .25*alpha[s]+.5*alpha[d])
            check(gl.error() == 0 and tuple(pixels) == expected * 16,
                  f"blend {s},{d}: {tuple(pixels[:4])} vs {expected}")
    gl.disable(0x0BE2)
    print("GLSL120 RGBA16F 100 blend pairs, 1600 pixels: PASS")
