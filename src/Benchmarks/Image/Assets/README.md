# Image benchmark inputs

| File | Used by | Content |
|---|---|---|
| `Photo.png` | PNG decoding, Photo filters | A photo: Buzz Aldrin on the Moon, Apollo 11 (NASA, AS11-40-5903, public domain), 1024x1030 RGB, zlib level 6, 1,336,117 B |
| `Photo.jpg` | JPEG decoding | The same photo as JPEG, quality 85, 269,375 B |

Source: <https://commons.wikimedia.org/wiki/File:Aldrin_Apollo_11_original.jpg>. The 1920-pixel thumbnail resized to
1024x1030 with Pillow (LANCZOS), saved as PNG (`compress_level=6`) and as JPEG (`quality=85`).

sha256:

    8b01046a62e06a0736fda9f30b1cc02524f0be87b8e894e2a432b3abe37457f5  Photo.png
    ac37cfec219a2154b0b6e0657b38ee230b37074036d7e32013dc27d88f518c45  Photo.jpg
