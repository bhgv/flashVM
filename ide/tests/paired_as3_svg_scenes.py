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
