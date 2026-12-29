# Copyright (c) 2026 bhgv
# EN: Independently render AGAL2 mip before/after divergent flow using EGL/Mesa.
# RU: Независимый растр mip AGAL2 до/после ветвления через EGL/Mesa.
import ctypes as C
import sys


# EN: Bind the same exact texture colors/coordinates as the CPU fixture.
# RU: Привязать те же точные цвета текстур/координаты, что в CPU-тесте.
def flow_mip_pixels(gl, program, es, check):
    attr = gl.attrib(program, b"fvm_va0")
    check(attr >= 0, "flow mip attribute")
    textures = (C.c_uint * 2)()
    gl.gen_textures(2, textures)
    try:
        for unit, slot in enumerate((8, 15)):
            location = gl.uniform(program, f"fvm_fs{slot}".encode())
            check(location >= 0, "flow mip sampler")
            gl.active_texture(0x84C0 + unit)
            gl.bind_texture(0x0DE1, textures[unit])
            for parameter, value in ((0x2800, 0x2600),
                                     (0x2801, 0x2700 if unit else 0x2600),
                                     (0x2802, 0x812F), (0x2803, 0x812F)):
                gl.tex_parameter(0x0DE1, parameter, value)
            palette = ((255, 0, 0, 255), (255, 255, 0, 255),
                       (0, 255, 255, 255), (0, 0, 255, 255)) if unit else ((0, 0, 0, 255),)
            for level, color in enumerate(palette):
                side = (8 >> level) if unit else 1
                data = (C.c_ubyte * (side * side * 4))(*(color * (side * side)))
                gl.tex_image(0x0DE1, level, 0x1908, side, side, 0, 0x1908, 0x1401, data)
            gl.uniform1i(location, unit)
        for row, value in enumerate(((-.5, 0, 0, 0), (.5, 0, 0, 1))):
            uniform = gl.uniform(program, f"fvm_fc{row}".encode())
            check(uniform >= 0, "flow mip uniform")
            gl.uniform4f(uniform, *value)
        vertices = (C.c_float * 12)(-1, -1, 0, 1, 3, -1, 0, 1, -1, 3, 0, 1)
        gl.viewport(0, 0, 4, 4)
        gl.disable(0x0BD0)
        gl.enable_attrib(attr)
        gl.attrib_pointer(attr, 4, 0x1406, 0, 0, C.cast(vertices, C.c_void_p))
        gl.draw(0x0004, 0, 3)
        gl.finish()
        pixels = (C.c_ubyte * 64)()
        gl.read(0, 0, 4, 4, 0x1908, 0x1401, pixels)
        expected = ((0, 255, 255, 255) * 2 + (255, 0, 255, 255) * 2) * 4
        check(gl.error() == 0 and tuple(pixels) == expected, f"flow mip pixels {tuple(pixels)}")
    finally:
        gl.delete_textures(2, textures)
    print(f"{'ESSL100' if es else 'GLSL120'} AGAL2 converged flow mip, 16 pixels: PASS")


# EN: Standalone invocation with generated shader pairs and expression corpus.
# RU: Самостоятельный запуск с парами шейдеров и корпусом выражений.
def main():
    from graphics_program_mesa import render
    if len(sys.argv) != 7:
        raise SystemExit("usage: graphics_program_flow_mip_mesa.py v120 f120 all120 v100 f100 all100")
    render(False, *sys.argv[1:4], converged_mip=True)
    render(True, *sys.argv[4:7], converged_mip=True)


if __name__ == "__main__":
    main()
