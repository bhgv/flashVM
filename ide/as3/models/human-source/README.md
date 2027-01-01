# MakeHuman-derived source geometry

The files in this directory are textual derived geometry, UV coordinates, skeleton
positions and reduced skin weights from [MakeHuman](https://github.com/makehumancommunity/makehuman/tree/a8bc2d54ff0ac92e78ff71431b1023eda42bf482)
at revision `a8bc2d54ff0ac92e78ff71431b1023eda42bf482`. Source files:
`makehuman/data/3dobjs/base.obj`, `makehuman/data/rigs/default.mhskel`,
`makehuman/data/rigs/default_weights.mhw`,
`makehuman/data/targets/macrodetails/caucasian-female-young.target`.
These files explicitly declare CC0; the license text is preserved in [LICENSE.txt](LICENSE.txt).

Copyright (C) 2020/2021 Data Collection AB, Joel Palmius and Jonas Hauquier.
The original target copyright (C) 2014 Manuel Bastioni was transferred to other
MakeHuman team members in 2016, as stated in the upstream target file.
Derived source preparation and original painted outfit: Copyright (c) 2027 bhgv.

`import_makehuman.py` reproduces these derived files from a local checkout at
the exact revision. It morphs the base to the adult female target, preserves
body/hair/eye topology and UVs, omits unrelated helpers, and aggregates the
original skin weights into the 17-bone test skeleton. No MakeHuman executable,
network download or binary texture is needed to generate the examples.

This asset is not a copy of Gallacia Santos from CrimeCraft.
