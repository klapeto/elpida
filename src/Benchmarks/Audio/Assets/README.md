# Audio benchmark inputs

`FlacDecodingInput.flac` (FLAC decoding): 10 s of the overture of Mozart's Le nozze di Figaro, K. 492, played by the
Musopen Symphony (public domain), from 60 s to 70 s, stereo, 44.1 kHz, 16 bit, FLAC compression level 5, 901,035 B.
Source: <https://commons.wikimedia.org/wiki/File:Mozart_-_Le_nozze_di_Figaro,_K492_-_Overture_(Musopen_Symphony).flac>
(48 kHz, 24 bit, sha256 `484cb77a1a5ba764c17128e385058baefc0cf2076c542bc07cb91b05450d121d`):

    ffmpeg -ss 60 -t 10 -i figaro.flac -c:a flac -sample_fmt s16 -ar 44100 -ac 2 -compression_level 5 FlacDecodingInput.flac

sha256:

    ab667803afe278e0736c569ce80f85c7fc796df732e7855a280928071a7b9306  FlacDecodingInput.flac
