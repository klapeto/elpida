# Math benchmark inputs

## `SpectrogramInput.s16` (Spectrogram)

10 s of the overture of Mozart's Le nozze di Figaro, K. 492, played by the Musopen Symphony (public domain), from
60 s to 70 s: 16-bit little-endian mono PCM at 44.1 kHz, 882,000 B. Source:
<https://commons.wikimedia.org/wiki/File:Mozart_-_Le_nozze_di_Figaro,_K492_-_Overture_(Musopen_Symphony).flac>
(48 kHz, 24 bit, sha256 `484cb77a1a5ba764c17128e385058baefc0cf2076c542bc07cb91b05450d121d`):

    ffmpeg -ss 60 -t 10 -i figaro.flac -c:a flac -sample_fmt s16 -ar 44100 -ac 2 -compression_level 5 audio.flac
    ffmpeg -i audio.flac -f s16le -ac 1 SpectrogramInput.s16

(`audio.flac` is `src/Benchmarks/Audio/Assets/FlacDecodingInput.flac`.)

## `RoadNetwork.txt` (Route finding)

The drivable roads of central Cambridge, UK: 25,285 junctions and road points, 26,452 road segments (the largest
connected part). Format: a line "nodes segments", one line "latitude longitude" per node (in 1e-7 degrees), one line
"node node" per segment.

**Data © OpenStreetMap contributors, available under the Open Database License (ODbL) 1.0:
<https://www.openstreetmap.org/copyright>.** This file is a derived database of OpenStreetMap and is itself available
under the ODbL. Elpida shows the attribution in the benchmark's description and in its About pages.

Made from the Overpass API, data of 2026-12-12T21:37:27Z:

    [out:json][date:"2026-12-12T21:37:27Z"];
    way["highway"~"^(motorway|trunk|primary|secondary|tertiary|unclassified|residential|living_street|service|motorway_link|trunk_link|primary_link|secondary_link|tertiary_link)$"](52.170,0.070,52.230,0.170);
    (._;>;);out skel qt;

then `python3 make-roads.py osm.json RoadNetwork.txt` (`docs/development/spread-sweep-results/candidates-2026-12-12/inputs/make-roads.py`).

sha256:

    71587a5135bf94fc3662649eaa319a76bf73de108f6e314b04feff1d29b2ca77  SpectrogramInput.s16
    0eec8293f7dd5832f0da9e7befcce93740a620e4fa185842123d425f111bc88b  RoadNetwork.txt
