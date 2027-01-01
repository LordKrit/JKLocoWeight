# Puts the clips of the weight mode behind the last frame of any Movie Duels skeleton (_humanoid.gla, pal_f9.gla ...) and writes the table for it.
#   add_clips.py <in.gla> <out.gla> <md_loco.bin to write>
# Every frame the skeleton has keeps its number, so animation.cfg stays as it is. Put both files into a pk3:
#   models/players/_humanoid/<name>.gla   and   ext_data/md_loco.bin
# One table serves all skeletons: they all need the same number of frames before the clips are added. Only standard Python.
import sys, os, struct
import clipsw
def main(src, dst, table):
    D = clipsw.data(False); d = open(src, 'rb').read(); n = clipsw.head(d)[0]
    out, k = clipsw.extend(d, D, n); t = bytearray(D[4]); struct.pack_into('<i', t, 4, n)
    open(dst, 'wb').write(out); open(table, 'wb').write(t); print('%s: %d -> %d frames' % (os.path.basename(src), n, k))
if __name__ == '__main__':
    if len(sys.argv) != 4: sys.exit('add_clips.py <in.gla> <out.gla> <md_loco.bin to write>')
    main(*sys.argv[1:])
