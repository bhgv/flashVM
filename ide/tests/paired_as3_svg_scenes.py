# Copyright (c) 2026 bhgv
# EN: Checked editable SVG scenes used by the native AS3 SDL replay.
# RU: Проверенные сцены SVG для штатного воспроизведения SDL в AS3.


SCENE = """<svg xmlns="http://www.w3.org/2000/svg" width="1000" height="600" viewBox="0 0 1000 600">
  <metadata id="flashvm-scene-v1">
M|4|4
N|3|Arrival
L|Back|1
K|1
P|base|0|2382532|0|1|~|M 130 150 L 430 150 L 430 450 L 130 450 Z
L|Front|1
K|1
P|mark|0|14697540|0|1|~|M 520 150 L 830 150 L 830 450 L 520 450 Z
K|3
P|mark|0|2267477|0|1|~|M 590 150 L 935 150 L 935 450 L 590 450 Z
L|Hidden|0
K|1
P|hidden|0|10040251|0|1|~|M 120 40 L 860 40 L 860 140 L 120 140 Z
</metadata>
  <path id="base" fill="#245ac4" d="M 130 150 L 430 150 L 430 450 L 130 450 Z"/>
  <path id="mark" fill="#e04444" d="M 520 150 L 830 150 L 830 450 L 520 450 Z"/>
</svg>
"""  # EN/RU: Held keys, frame label and a hidden track / удерживаемые ключи, метка и скрытый слой.


NESTED = """<svg xmlns="http://www.w3.org/2000/svg" width="1000" height="600" viewBox="0 0 1000 600">
  <metadata id="flashvm-scene-v1">
M|4|4
N|2|Green
V|1|Leaf|2267477|0|1|~|M 0 0 L 100 0 L 100 60 L 0 60 Z
T|2|Pulse|1|pulse_link|100|60
L|PulseArt|1
K|1
P|red|0|14697540|0|1|~|M 0 0 L 100 0 L 100 60 L 0 60 Z
K|2
P|green|1|2382532|0|1|~|M 0 0 L 100 0 L 100 60 L 0 60 Z
K|3
E|2
T|3|Holder|2|holder_link|120|80
L|HolderArt|1
K|1
P|child|2|2382532|0|1|~|M 10 10 L 110 10 L 110 70 L 10 70 Z
E|3
L|Back|1
K|1
P|base|0|2382532|0|1|~|M 90 200 L 310 200 L 310 490 L 90 490 Z
L|Front|1
K|1
P|main|3|2382532|0|1|~|M 320 60 L 920 60 L 920 460 L 320 460 Z
</metadata>
  <path id="base" fill="#245ac4" d="M 90 200 L 310 200 L 310 490 L 90 490 Z"/>
  <path id="main" fill="#e04444" d="M 370 110 L 870 110 L 870 410 L 370 410 Z"/>
</svg>
"""  # EN/RU: Independent child keys in a static parent / независимые ключи в статичном родителе.


TWEEN = """<svg xmlns="http://www.w3.org/2000/svg" width="1000" height="600" viewBox="0 0 1000 600">
  <metadata id="flashvm-scene-v1">
M|4|3
N|2|Midpoint
V|1|Leaf|2267477|0|1|~|M 0 0 L 170 0 L 170 160 L 0 160 Z
L|Motion|1
K|1|1
P|shared|1|0|0|1|~|M 160 330 L 330 330 L 330 490 L 160 490 Z
K|3
P|shared|1|0|0|1|~|M 680 330 L 850 330 L 850 490 L 680 490 Z
L|Shape|1
K|1|4
P|direct|0|14697540|0|1|~|M 160 125 L 330 125 L 330 285 L 160 285 Z
K|3
P|direct|0|14697540|0|1|~|M 680 125 L 850 125 L 850 285 L 680 285 Z
</metadata>
  <path id="shared" fill="#229955" d="M 160 330 L 330 330 L 330 490 L 160 490 Z"/>
  <path id="direct" fill="#e04444" d="M 160 125 L 330 125 L 330 285 L 160 285 Z"/>
</svg>
"""  # EN/RU: Independent motion and shape spans / интервалы движения и формы.


TWEEN_RESAMPLED = TWEEN.replace(
    "M 680 125 L 850 125 L 850 285 L 680 285 Z",
    "M 680 125 L 680 285 L 850 285 L 850 125 Q 805 125 765 125 Z",
)  # EN/RU: Reversed key with an extra curved span / обратный ключ с дополнительной кривой.


# EN: Embed the same checked bitmap in a group definition and its ordinary SVG cover.
# RU: Поместить проверенный растр в определение группы и её обычную SVG-обложку.
def mixed_scene(bitmap, with_as3=False):
    source = "this.graphics.beginFill(0x35cc46); this.graphics.drawRect(10, 4, 76, 35); this.graphics.endFill();"
    variant = f"U|2|3|{source.encode().hex()}\n" if with_as3 else ""
    return f"""<svg xmlns="http://www.w3.org/2000/svg" width="1000" height="600" viewBox="0 0 1000 600">
  <metadata id="flashvm-scene-v1">
M|4|1
N|1|Card
B|1|Photo|png|96|64|{bitmap}
G|2|Artwork|2
A|1|0|0|1|~|M 20 20 L 116 20 L 116 84 L 20 84 Z|photo
A|0|14697540|0|1|~|M 125 20 L 200 20 L 200 84 L 125 84 Z|ink
C|2|1|card_link|220|120|~
{variant}L|Artwork|1
K|1
P|card|2|0|0|1|~|M 100 100 L 540 100 L 540 340 L 100 340 Z
</metadata>
  <g id="card">
  <image width="96" height="64" transform="matrix(2 0 0 2 140 140)" href="data:image/png;base64,{bitmap}"/>
  <path fill="#e04444" d="M 350 140 L 500 140 L 500 268 L 350 268 Z"/>
  </g>
</svg>
"""


# EN: Attach root and child AS2, first-frame AS1 and a labeled button destination.
# RU: Добавить AS2 корня и клипа, AS1 первого кадра и переход кнопки по метке.
def scripted_scene():
    first = 'this.phase = "first"; stop();'.encode().hex()
    second = 'this.phase = "arrived"; stop();'.encode().hex()
    pulse = 'this.phase = "pulse";'.encode().hex()
    initial = "trace(101);".encode().hex()
    inactive = "trace(202);".encode().hex()
    return (
        NESTED.replace("N|2|Green\n", f"N|2|Green\nS|1|{first}\nS|2|{second}\n")
        .replace("L|PulseArt|1", f"S|2|{pulse}\nL|PulseArt|1")
        .replace("E|2\n", f"E|2\nU|2|1|{initial}\n")
        .replace("L|HolderArt|1", f"S|1|{pulse}\nL|HolderArt|1")
        .replace("E|3\n", f"E|3\nU|3|1|{inactive}\n")
        .replace(
            "</metadata>",
            "L|Controls|1\nK|1\nP|jump|0|2382532|0|1|~|M 90 200 L 310 200 L 310 310 L 90 310 Z|2\n</metadata>",
        )
    )
