# Steps of a Frame

The game once measured the time of the steps of a frame. The measurement is empty in this version ([`profile_scope.cpp`](../src/game/profile_scope.cpp)), but the names of the steps are still in the executable. They are original names, so they show what each function does.

Each function creates an `EProfileScope` with the name. A function that has more than one name measures parts of itself.

| Function | Size | Name of the Step | Matched |
|---|---|---|---|
| `0x00419a90` | 2,647 | Draw Decals | No |
| `0x0042f9c0` | 130 | Draw Trails | No |
| `0x00446460` | 137 | Draw Default Fragments | No |
| `0x004464f0` | 166 | Draw Opaque Fragments | No |
| `0x004465a0` | 1,121 | Draw Transparent Fragments | No |
| `0x00446a10` | 279 | Draw Volume Fog Fragments | No |
| `0x00446b30` | 220 | Draw Glare Fragments | No |
| `0x00446c10` | 321 | Draw Distortion Fragments | No |
| `0x00446d60` | 150 | Draw Z-buffer Fragments | No |
| `0x00446e00` | 153 | Draw Entity Default | No |
| `0x00446ea0` | 157 | Draw Entity Basic | No |
| `0x00446f40` | 186 | Draw Entity Constant Color | No |
| `0x00447000` | 153 | Draw Entity Z Only | No |
| `0x004470a0` | 182 | Draw Entity Stencil Only | No |
| `0x00447160` | 166 | Draw Entity Distortion | No |
| `0x00447210` | 168 | Draw Entity Coyote | No |
| `0x00478280` | 1,734 | Draw Patches | No |
| `0x00479a50` | 3,516 | Draw Splines | No |
| `0x0047d510` | 1,046 | Draw Sprites | Yes |
| `0x0048a2f0` | 3,048 | Draw Water | No |
| `0x004aee50` | 609 | Draw Particle Emitter | No |
| `0x004fbda0` | 10,780 | Init Frame | No |
| `0x004fbda0` | 10,780 | Run Scripts | No |
| `0x004fbda0` | 10,780 | Preprocess Mesh Fragments | No |
| `0x004fbda0` | 10,780 | Preprocess Particles | No |
| `0x004fe7c0` | 1,284 | Simulate Frame | No |
| `0x0050f1b0` | 290 | Render Auras To Screen | No |
| `0x0050fe80` | 112 | Reflections | No |
| `0x0050fef0` | 2,220 | Reflection | No |
| `0x0050fef0` | 2,220 | WorldGeo | No |
| `0x0050fef0` | 2,220 | Ents | No |
| `0x00510840` | 1,539 | Monitors To Texture | No |
| `0x00510e50` | 1,105 | Clairvoyance Cloud | No |
| `0x005112b0` | 665 | Clairvoyance Tint | No |
| `0x00511830` | 1,544 | Glare To Texture | No |
| `0x00511e40` | 119 | Glare To Screen | No |
| `0x005123d0` | 4,136 | Projected Shadows To Texture | No |
| `0x00513400` | 1,991 | Projected Lights To Texture | No |
| `0x00515610` | 2,861 | Draw Skybox | No |
| `0x00515610` | 2,861 | Draw Skybox | No |
| `0x005163b0` | 838 | Blit Texture | No |
| `0x00516700` | 828 | Blit Texture Filtered | No |
| `0x00516a40` | 510 | Blit Texture Averaged | No |
| `0x00516c40` | 532 | Blit Texture Alpha Masked | No |
| `0x00516e60` | 704 | Blit Texture Distorted | No |
| `0x00517120` | 568 | Blit Texture Cubemap | No |
| `0x00517360` | 191 | Create Downsampled Z-Buffer | No |
| `0x00517420` | 1,220 | Apply Distortion To Screen | No |
