"""Write DATA/SOUND/sounds.idx: for every sound its file size and its decoded size.

At start the game asks for the decoded size of all ~2000 sounds.  Reading that from the Ogg files means opening every
one of them, which on a Raspberry Pi's SD card is many seconds of black screen.  The portable build reads this list
instead; a sound that is missing from it, or whose file size differs, is still read from its file.

usage: python make_sound_index.py <DATA folder> [<DATA folder> ...]
"""
import os, struct, sys


def pcm_size(path):
    with open(path, "rb") as f:
        d = f.read()
    i = d.rfind(b"OggS")
    if i < 0 or i + 14 > len(d):
        return None
    return (struct.unpack_from("<I", d, i + 6)[0] * 4) & 0xFFFFFFFF      # frames * 2 channels * 2 bytes


for data in sys.argv[1:]:
    names = {n.lower(): n for n in os.listdir(data)}
    sound = os.path.join(data, names["sound"])
    lines = []
    for n in sorted(os.listdir(sound), key=str.lower):
        if n.lower().endswith(".ogg"):
            p = os.path.join(sound, n)
            size = pcm_size(p)
            if size is not None:
                lines.append("%s\t%d\t%d\n" % (n, os.path.getsize(p), size))
    with open(os.path.join(sound, "sounds.idx"), "w", encoding="latin-1", newline="\n") as f:
        f.writelines(lines)
    print("%s: %d sounds" % (os.path.join(sound, "sounds.idx"), len(lines)))
