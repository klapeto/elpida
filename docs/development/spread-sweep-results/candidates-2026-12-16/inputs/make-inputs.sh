#!/bin/bash
# How the inputs of the 2026-12-16 candidates were made (run from the repository root; IN is created). Downloads are
# not kept in the repository; their checksums are in sha256.txt.
#   - files.tar: the 1.25 MB tar of real files inflated from the zlib decompression benchmark's input
#   - Wikipedia "Earth" (CC BY-SA) in en, el, ru, vi, ar, hi via the MediaWiki API (revisions in README.md)
#   - Noto Sans, Noto Sans Arabic, Noto Sans Devanagari (OFL) from notofonts.github.io
#   - Big Buck Bunny 720p (Blender Foundation, CC BY 3.0), download.blender.org/peach/bigbuckbunny_movies
#   - MobileNetV2 (mobilenetv2-12.onnx, ONNX model zoo, Apache-2.0)
set -euo pipefail
IN=${IN:-out/claude/cand2-in}
mkdir -p "$IN/raw"
A=src/Benchmarks

python3 -I -c "import zlib,sys; open(sys.argv[2],'wb').write(zlib.decompress(open(sys.argv[1],'rb').read()))" \
	$A/Compression/Assets/ZlibDecompressionInput.zz "$IN/files.tar"
zstd -q -19 -f "$IN/files.tar" -o "$IN/files.tar.zst"	# zstd 1.5.5
xz -6 -k -c "$IN/files.tar" > "$IN/files.tar.xz"	# xz 5.4.5

B=https://github.com/notofonts/notofonts.github.io/raw/main/fonts
for f in NotoSans/hinted/ttf/NotoSans-Regular.ttf NotoSansArabic/hinted/ttf/NotoSansArabic-Regular.ttf \
	NotoSansDevanagari/hinted/ttf/NotoSansDevanagari-Regular.ttf; do
	curl -sfL -o "$IN/$(basename $f)" "$B/$f"
done

# Wikipedia: plain-text extract of the current revision, then up to about 16 KB of whole paragraphs per language
# (headings and lines under 40 bytes dropped); the line format is font<TAB>language<TAB>paragraph
python3 -I - "$IN" <<'EOF'
import json, sys, urllib.parse, urllib.request
out_dir = sys.argv[1]
pages = {"en": ("Earth", 0), "el": ("Γη", 0), "ru": ("Земля", 0), "vi": ("Trái Đất", 0), "ar": ("الأرض", 1),
         "hi": ("पृथ्वी", 2)}
lines = []
for lang, (title, font) in pages.items():
    q = urllib.parse.urlencode({"action": "query", "prop": "extracts|revisions", "rvprop": "ids", "explaintext": 1,
                                "titles": title, "format": "json", "redirects": 1})
    req = urllib.request.Request(f"https://{lang}.wikipedia.org/w/api.php?{q}",
                                 headers={"User-Agent": "elpida-benchmark-input-fetch/1.0"})
    page = next(iter(json.load(urllib.request.urlopen(req))["query"]["pages"].values()))
    total = 0
    for line in page["extract"].splitlines():
        line = line.strip()
        if not line or line.startswith("=") or len(line) < 40:
            continue
        if total >= 16384:
            break
        lines.append(f"{font}\t{lang}\t{line}")
        total += len(line.encode())
open(f"{out_dir}/text.tsv", "w", encoding="utf-8").write("\n".join(lines) + "\n")
EOF

# Video: 4 s from 60 s into the movie, raw I420, and a Constrained Baseline H.264 stream of it (ffmpeg 6, libx264)
curl -sfL -o "$IN/raw/bbb720.zip" https://download.blender.org/peach/bigbuckbunny_movies/big_buck_bunny_720p_h264.mov.zip
unzip -o -q "$IN/raw/bbb720.zip" -d "$IN/raw"
ffmpeg -hide_banner -loglevel error -ss 60 -t 4 -i "$IN/raw/big_buck_bunny_720p_h264.mov" -an -pix_fmt yuv420p \
	-f rawvideo -y "$IN/bbb-720p-4s.yuv"
ffmpeg -hide_banner -loglevel error -f rawvideo -pix_fmt yuv420p -s 1280x720 -r 24 -i "$IN/bbb-720p-4s.yuv" \
	-c:v libx264 -preset medium -crf 23 -profile:v baseline -f h264 -y "$IN/bbb-720p-4s.h264"

# Audio for Opus: the FLAC decoding input at 48 kHz stereo; photo for WebP: the image benchmarks' photo as RGB
ffmpeg -hide_banner -loglevel error -i $A/Audio/Assets/FlacDecodingInput.flac -ar 48000 -ac 2 -f s16le \
	-y "$IN/audio-48k-stereo.s16"
ffmpeg -hide_banner -loglevel error -i $A/Image/Assets/Photo.png -f rawvideo -pix_fmt rgb24 -y "$IN/photo.rgb"

# Image classification: the photo scaled to cover 256x256, center-cropped to 224x224, ImageNet-normalized, NCHW float
ffmpeg -hide_banner -loglevel error -i $A/Image/Assets/Photo.png \
	-vf "scale=256:256:force_original_aspect_ratio=increase,crop=224:224" -f rawvideo -pix_fmt rgb24 \
	-y "$IN/raw/photo-224.rgb"
python3 -I - "$IN/raw/photo-224.rgb" "$IN/mobilenet-input.f32" <<'EOF'
import sys, numpy as np
x = np.frombuffer(open(sys.argv[1], 'rb').read(), dtype=np.uint8).reshape(224, 224, 3).astype(np.float32) / 255
x = (x - np.array([0.485, 0.456, 0.406], np.float32)) / np.array([0.229, 0.224, 0.225], np.float32)
x.transpose(2, 0, 1).astype('<f4').tofile(sys.argv[2])
EOF

# The model: fix-reshape.py (onnx 1.23.2), then onnx2c 1154edb (built in ubuntu:24.04, protobuf 3.21, its -Werror
# removed) writes mobilenetv2.c, compiled into the candidate plugin (libs/mobilenet)
curl -sfL -o "$IN/raw/mobilenetv2-12.onnx" \
	https://github.com/onnx/models/raw/main/validated/vision/classification/mobilenet/model/mobilenetv2-12.onnx
