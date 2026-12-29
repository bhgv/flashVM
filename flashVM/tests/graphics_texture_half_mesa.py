# Copyright (c) 2026 bhgv
# EN: Actual GL half texture sampling using independently uploaded binary16.
# RU: Выборка настоящей GL half-текстуры из независимо загруженного binary16.
import ctypes as C
import sys


# EN: Sample (-1, 2 and a subnormal) then scale before RGBA8 framebuffer.
# RU: Выбрать (-1, 2 и субнормальное), масштабировать до framebuffer RGBA8.
def half_pixels(gl, program, es, check):
    attr = gl.attrib(program, b"fvm_va0")
    sampler = gl.uniform(program, b"fvm_fs0")
    check(attr >= 0 and sampler >= 0, "half texture registers")
    tex = C.c_uint()
    gl.gen_textures(1, C.byref(tex))
    try:
        gl.bind_texture(0x0DE1, tex)
        for parameter, value in ((0x2800, 0x2600), (0x2801, 0x2600),
                                 (0x2802, 0x812F), (0x2803, 0x812F)):
            gl.tex_parameter(0x0DE1, parameter, value)
        raw = (C.c_ushort * 16)(0x4000, 0xbc00, 0x0001, 0x3c00,
                                0x4400, 0xc200, 0x8001, 0x3800,
                                0x4600, 0x3c00, 0x0400, 0,
                                0x4800, 0x4200, 0x8400, 0x4000)
        gl.tex_image(0x0DE1, 0, 0x1908 if es else 0x881A, 2, 2, 0,
                     0x1908, 0x8D61 if es else 0x140B, raw)
        check(gl.error() == 0, "half upload")
        gl.uniform1i(sampler, 0)
        for row, value in enumerate(((.25, .25, 0, 0), (.25, -.5, 0, 1))):
            loc = gl.uniform(program, f"fvm_fc{row}".encode())
            check(loc >= 0, "half uniform")
            gl.uniform4f(loc, *value)
        vertices = (C.c_float * 12)(-1, -1, 0, 1, 3, -1, 0, 1, -1, 3, 0, 1)
        gl.viewport(0, 0, 4, 4)
        gl.disable(0x0BD0)
        gl.enable_attrib(attr)
        gl.attrib_pointer(attr, 4, 0x1406, 0, 0, C.cast(vertices, C.c_void_p))
        gl.draw(0x0004, 0, 3)
        gl.finish()
        pixels = (C.c_ubyte * 64)()
        gl.read(0, 0, 4, 4, 0x1908, 0x1401, pixels)
        check(gl.error() == 0 and tuple(pixels) == (128, 128, 0, 255) * 16,
              f"half pixels {tuple(pixels)}")
    finally:
        gl.delete_textures(1, C.byref(tex))
    print(f"{'ESSL100' if es else 'GLSL120'} RGBA16F texture sample, 16 pixels: PASS")


# EN: Accept two generated shader pairs and expression corpus.
# RU: Принять две сгенерированные пары и корпус выражений.
def main():
    from graphics_program_mesa import render
    if len(sys.argv) != 7:
        raise SystemExit("usage: graphics_texture_half_mesa.py v120 f120 all120 v100 f100 all100")
    render(False, *sys.argv[1:4], half_texture=True)
    render(True, *sys.argv[4:7], half_texture=True)


if __name__ == "__main__":
    main()
