/* Ogg Vorbis -> raw 16-bit stereo PCM for the portable build: libvorbisfile when it is available (HAVE_VORBIS), otherwise
 * silence of the right length (a build for testing without the library). */
#include "bm.h"
#include "vfs.h"
#include "host.h"
#include <stdlib.h>
#include <string.h>
#include <strings.h>

/* sounds.idx, next to the sounds (tools/make_sound_index.py): "name <tab> file size <tab> decoded size" per line.  The
   game asks for the size of every sound at start; opening some 2000 files for that is seconds of black screen on an SD
   card. */
typedef struct { const char *name; DWORD file, pcm; } sound_t;
static sound_t *idx;
static int nidx;
static int idx_cmp(const void *a, const void *b) { return strcasecmp(((const sound_t *)a)->name, ((const sound_t *)b)->name); }
static void idx_load(const char *dir, size_t dirlen) {
    HANDLE (*cf)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE) = bm_api("kernel32.dll", "CreateFileA");
    DWORD (*gfs)(HANDLE, LPDWORD) = bm_api("kernel32.dll", "GetFileSize");
    BOOL (*rf)(HANDLE, LPVOID, DWORD, LPDWORD, LPOVERLAPPED) = bm_api("kernel32.dll", "ReadFile");
    BOOL (*ch)(HANDLE) = bm_api("kernel32.dll", "CloseHandle");
    char file[1024], *text, *line, *end; DWORD size, got = 0; HANDLE h; int cap = 0;
    snprintf(file, sizeof file, "%.*ssounds.idx", (int)dirlen, dir);
    h = cf(file, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
    if (h == INVALID_HANDLE_VALUE) return;
    size = gfs(h, 0);
    text = size < 0x1000000 ? malloc((size_t)size + 1) : 0;           /* kept: the names point into it */
    if (text) rf(h, text, size, &got, 0);
    ch(h);
    if (!text) return;
    text[got] = 0;
    for (line = text; line < text + got; line = end + 1) {
        char *t1, *t2;
        end = strchr(line, '\n');
        if (!end) break;
        *end = 0;
        t1 = strchr(line, '\t');
        t2 = t1 ? strchr(t1 + 1, '\t') : 0;
        if (!t2) continue;
        *t1 = 0;
        if (nidx == cap) { sound_t *grown = realloc(idx, (size_t)(cap = cap ? cap * 2 : 2048) * sizeof *idx); if (!grown) break; idx = grown; }
        idx[nidx].name = line; idx[nidx].file = (DWORD)strtoul(t1 + 1, 0, 10); idx[nidx].pcm = (DWORD)strtoul(t2 + 1, 0, 10); nidx++;
    }
    if (nidx) qsort(idx, (size_t)nidx, sizeof *idx, idx_cmp);
}
/* the decoded size from the list, or 0 when the list does not know this very file */
static DWORD idx_find(const char *path, DWORD filesize) {
    static int loaded;
    const char *name = path + strlen(path); sound_t key, *hit;
    while (name > path && name[-1] != '/' && name[-1] != '\\') name--;
    if (!loaded) { loaded = 1; idx_load(path, (size_t)(name - path)); }
    if (!nidx) return 0;
    key.name = name;
    hit = bsearch(&key, idx, (size_t)nidx, sizeof *idx, idx_cmp);
    return hit && hit->file == filesize ? hit->pcm : 0;
}

/* fallback: the size of the Ogg file itself, as the folder listing reports it */
DWORD bm_ogg_pcm_size(const char *path, DWORD fallback) {
    DWORD known = idx_find(path, fallback);
    if (known) return known;
    HANDLE (*cf)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE) = bm_api("kernel32.dll", "CreateFileA");
    DWORD (*gfs)(HANDLE, LPDWORD) = bm_api("kernel32.dll", "GetFileSize");
    DWORD (*sfp)(HANDLE, LONG, PLONG, DWORD) = bm_api("kernel32.dll", "SetFilePointer");
    BOOL (*rf)(HANDLE, LPVOID, DWORD, LPDWORD, LPOVERLAPPED) = bm_api("kernel32.dll", "ReadFile");
    BOOL (*ch)(HANDLE) = bm_api("kernel32.dll", "CloseHandle");
    HANDLE h = cf(path, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
    unsigned char buf[70000]; DWORD size, got = 0, res = fallback, want; int i, found = 0;
    if (h == INVALID_HANDLE_VALUE) return fallback;
    size = gfs(h, 0);
    for (want = 8192; !found; want = sizeof buf) {          /* the last page is nearly always within the last 8 KB */
        sfp(h, size > want ? (LONG)(size - want) : 0, 0, FILE_BEGIN);
        rf(h, buf, want, &got, 0);
        for (i = (int)got - 14; i >= 0; i--)
            if (buf[i] == 'O' && buf[i + 1] == 'g' && buf[i + 2] == 'g' && buf[i + 3] == 'S') {
                unsigned lo = buf[i + 6] | (buf[i + 7] << 8) | (buf[i + 8] << 16) | ((unsigned)buf[i + 9] << 24);
                res = lo * 4;                                 /* frames * 2 channels * 2 bytes */
                found = 1;
                break;
            }
        if (want == sizeof buf || want >= size) break;
    }
    ch(h);
    return res;
}

#ifdef HAVE_VORBIS
/* libvorbisfile without its headers: the functions used, and an opaque buffer for the decoder state (link with
   -l:libvorbisfile.so.3) */
typedef int64_t ogg_int64_t;
typedef struct { char buf[8192] __attribute__((aligned(16))); } OggVorbis_File;
typedef struct { size_t (*read_func)(void *, size_t, size_t, void *); int (*seek_func)(void *, ogg_int64_t, int);
                 int (*close_func)(void *); long (*tell_func)(void *); } ov_callbacks;
typedef struct { int version, channels; long rate, bitrate_upper, bitrate_nominal, bitrate_lower, bitrate_window; void *codec_setup; } vorbis_info;
int ov_open_callbacks(void *ds, OggVorbis_File *vf, const char *initial, long ibytes, ov_callbacks cb);
vorbis_info *ov_info(OggVorbis_File *vf, int link);
ogg_int64_t ov_pcm_total(OggVorbis_File *vf, int link);
long ov_read(OggVorbis_File *vf, char *buf, int len, int bigendian, int word, int sgned, int *bitstream);
int ov_clear(OggVorbis_File *vf);
typedef struct { const unsigned char *p; size_t n, pos; } memsrc_t;
static size_t cb_read(void *ptr, size_t size, size_t nmemb, void *ds) {
    memsrc_t *m = ds; size_t want = size * nmemb, left = m->n - m->pos;
    if (want > left) want = left;
    memcpy(ptr, m->p + m->pos, want); m->pos += want;
    return size ? want / size : 0;
}
static int cb_seek(void *ds, ogg_int64_t off, int whence) {
    memsrc_t *m = ds; ogg_int64_t np = whence == SEEK_SET ? off : whence == SEEK_CUR ? (ogg_int64_t)m->pos + off : (ogg_int64_t)m->n + off;
    if (np < 0 || np > (ogg_int64_t)m->n) return -1;
    m->pos = (size_t)np; return 0;
}
static long cb_tell(void *ds) { return (long)((memsrc_t *)ds)->pos; }
unsigned char *bm_ogg_to_pcm(const unsigned char *ogg, DWORD n, DWORD *outsize) {
    memsrc_t src = { ogg, n, 0 };
    ov_callbacks cb = { cb_read, cb_seek, 0, cb_tell };
    OggVorbis_File vf; vorbis_info *vi; ogg_int64_t frames; unsigned char *out; unsigned pos = 0, total; int ch, bs;
    if (ov_open_callbacks(&src, &vf, 0, 0, cb) < 0) return 0;
    vi = ov_info(&vf, -1); frames = ov_pcm_total(&vf, -1); ch = vi ? vi->channels : 2;
    if (frames <= 0 || ch < 1 || ch > 2 || frames > 0x3fffffff / 4) { ov_clear(&vf); return 0; }
    total = (unsigned)frames * 4;
    out = (unsigned char *)(uintptr_t)gmalloc(total + 16);
    if (!out) { ov_clear(&vf); return 0; }
    if (ch == 2) {
        while (pos < total) { long r = ov_read(&vf, (char *)out + pos, (int)(total - pos), 0, 2, 1, &bs); if (r <= 0) break; pos += (unsigned)r; }
    } else {
        short tmp[2048]; unsigned f = 0; unsigned short *dst = (unsigned short *)out;
        while (f < (unsigned)frames) {
            long r = ov_read(&vf, (char *)tmp, sizeof tmp, 0, 2, 1, &bs); unsigned i, cnt;
            if (r <= 0) break;
            cnt = (unsigned)r / 2;
            for (i = 0; i < cnt && f < (unsigned)frames; i++, f++) { dst[f * 2] = (unsigned short)tmp[i]; dst[f * 2 + 1] = (unsigned short)tmp[i]; }
        }
    }
    ov_clear(&vf);
    *outsize = total;
    return out;
}
#else
unsigned char *bm_ogg_to_pcm(const unsigned char *ogg, DWORD n, DWORD *outsize) {
    /* no decoder: the length of the sound from the last Ogg page, silence for the content */
    unsigned char *out; DWORD total = 0; long i;
    for (i = (long)n - 14; i >= 0; i--)
        if (ogg[i] == 'O' && ogg[i + 1] == 'g' && ogg[i + 2] == 'g' && ogg[i + 3] == 'S') {
            total = (ogg[i + 6] | (ogg[i + 7] << 8) | (ogg[i + 8] << 16) | ((DWORD)ogg[i + 9] << 24)) * 4;
            break;
        }
    if (!total) return 0;
    out = (unsigned char *)(uintptr_t)gmalloc(total + 16);
    if (!out) return 0;
    *outsize = total;
    return out;
}
#endif
