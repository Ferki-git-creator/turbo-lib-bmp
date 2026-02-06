// TURBOLIBBMP.H
// TurboLibBMP 0.1.1
// Single header BMP decoder and encoder
// *IMPORTANT* no allocations, no file IO, caller provides buffers
// License GPL-3.0
//
// This file is part of TurboLibBMP
// TurboLibBMP is free software you can redistribute it and or modify it
// under the terms of the GNU General Public License as published by
// the Free Software Foundation version 3
// TurboLibBMP is distributed in the hope that it will be useful
// but without any warranty without even the implied warranty of
// merchantability or fitness for a particular purpose
// See the GNU General Public License for more details
//
// You should have received a copy of the GNU General Public License
// along with this program

#define TLBMP_VERSION "0.1.2"

#ifndef TURBOLIBBMP_H
#define TURBOLIBBMP_H

// INCLUDES
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// PUBLIC TYPES

typedef enum tlbmp_rc {
    TLBMP_OK = 0,
    TLBMP_BAD_PARAM = 1,
    TLBMP_NOT_BMP = 2,
    TLBMP_TRUNCATED = 3,
    TLBMP_CORRUPT = 4,
    TLBMP_UNSUPPORTED = 5,
    TLBMP_TOO_SMALL = 6
} tlbmp_rc;

typedef enum tlbmp_out_fmt {
    TLBMP_OUT_RGBA32 = 1,
    TLBMP_OUT_BGRA32 = 2,
    TLBMP_OUT_RGB24  = 3,
    TLBMP_OUT_BGR24  = 4,
    TLBMP_OUT_RGB565 = 5
} tlbmp_out_fmt;

typedef enum tlbmp_in_fmt {
    TLBMP_IN_RGBA32 = 1,
    TLBMP_IN_BGRA32 = 2,
    TLBMP_IN_RGB24  = 3,
    TLBMP_IN_BGR24  = 4,
    TLBMP_IN_RGB565 = 5
} tlbmp_in_fmt;

typedef struct tlbmp_info {
    int32_t  width;
    int32_t  height;
    uint16_t bpp;
    uint32_t compression;
    uint32_t dib_size;
    uint32_t data_offset;
    uint32_t colors_used;
    int      top_down;

    // BITFIELDS ... VALID WHEN compression IS BI_BITFIELDS OR BI_ALPHABITFIELDS
    uint32_t r_mask;
    uint32_t g_mask;
    uint32_t b_mask;
    uint32_t a_mask;
} tlbmp_info;

// PUBLIC API

// tlbmp_get_info
// PARSES BMP HEADERS ONLY
// DOES NOT DECODE PIXELS
int tlbmp_get_info(const void *bmp, size_t bmp_size, tlbmp_info *out_info);

// tlbmp_decode
// DECODE BMP INTO USER BUFFER
// out_stride IN BYTES ... 0 MEANS TIGHT
// out_fmt IS tlbmp_out_fmt
int tlbmp_decode(const void *bmp, size_t bmp_size,
                 void *out_pixels, size_t out_size,
                 int out_stride, int out_fmt);

// HELPERS
size_t tlbmp_bytes_per_pixel(int fmt);
size_t tlbmp_tight_stride(int width, int fmt);

// ENCODE ... UNCOMPRESSED ONLY

// tlbmp_encode_bmp24_size
// RETURNS REQUIRED OUTPUT SIZE FOR 24BPP BMP
size_t tlbmp_encode_bmp24_size(int width, int height);

// tlbmp_encode_bmp24
// ENCODE USER PIXELS TO 24BPP BMP
// in_stride IN BYTES ... 0 MEANS TIGHT
// in_fmt IS tlbmp_in_fmt
int tlbmp_encode_bmp24(const void *pixels, int width, int height,
                       int in_stride, int in_fmt,
                       void *out_bmp, size_t out_size,
                       size_t *out_written);

// tlbmp_encode_bmp32_size
// RETURNS REQUIRED OUTPUT SIZE FOR 32BPP BMP
size_t tlbmp_encode_bmp32_size(int width, int height);

// tlbmp_encode_bmp32
// ENCODE USER PIXELS TO 32BPP BMP
int tlbmp_encode_bmp32(const void *pixels, int width, int height,
                       int in_stride, int in_fmt,
                       void *out_bmp, size_t out_size,
                       size_t *out_written);

#ifdef __cplusplus
} // extern C
#endif

#endif // TURBOLIBBMP_H

// IMPLEMENTATION

#ifdef TURBOLIBBMP_IMPLEMENTATION

// INTERNAL CONSTS
// BMP FILE HEADER IS 14 BYTES
// COMMON DIB HEADER IS 40 BYTES

#define TLBMP__U32_MAX 0xFFFFFFFFu
#define TLBMP__BI_RGB 0u
#define TLBMP__BI_RLE8 1u
#define TLBMP__BI_RLE4 2u
#define TLBMP__BI_BITFIELDS 3u
#define TLBMP__BI_ALPHABITFIELDS 6u

// INTERNAL HELPERS

static uint16_t tlbmp__u16le(const uint8_t *p)
{
    uint16_t v;
    v = (uint16_t)p[0] | (uint16_t)((uint16_t)p[1] << 8);
    return v;
}

static uint32_t tlbmp__u32le(const uint8_t *p)
{
    uint32_t v;
    v = (uint32_t)p[0]
      | ((uint32_t)p[1] << 8)
      | ((uint32_t)p[2] << 16)
      | ((uint32_t)p[3] << 24);
    return v;
}

static int32_t tlbmp__i32le(const uint8_t *p)
{
    int32_t v;
    v = (int32_t)tlbmp__u32le(p);
    return v;
}

static void tlbmp__w16le(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
}

static void tlbmp__w32le(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)((v >> 24) & 0xFFu);
}

static int tlbmp__range_ok(size_t base, size_t need, size_t size)
{
    int ok;
    ok = 0;
    if (base <= size) {
        if (need <= (size - base)) {
            ok = 1;
        }
    }
    return ok;
}

static uint32_t tlbmp__abs_u32_from_i32(int32_t v)
{
    uint32_t r;
    if (v < 0) {
        r = (uint32_t)(-v);
    } else {
        r = (uint32_t)v;
    }
    return r;
}

static size_t tlbmp__align4(size_t v)
{
    size_t r;
    r = (v + 3u) & ~(size_t)3u;
    return r;
}

static size_t tlbmp__src_row_stride_bits(int32_t width, uint16_t bpp)
{
    // ROW IS PADDED TO 4 BYTES ... FORMULA IN BITS THEN ROUND TO 32 BITS
    // ... (width * bpp + 31) / 32 * 4
    uint64_t bits;
    uint64_t words32;
    size_t bytes;
    bits = (uint64_t)(uint32_t)width * (uint64_t)(uint32_t)bpp;
    words32 = (bits + 31u) / 32u;
    bytes = (size_t)(words32 * 4u);
    return bytes;
}

static void tlbmp__mask_info(uint32_t mask, int *shift_out, int *bits_out)
{
    int shift;
    int bits;
    uint32_t m;
    shift = 0;
    bits = 0;
    m = mask;

    if (m != 0u) {
        while ((m & 1u) == 0u) {
            shift += 1;
            m >>= 1;
        }
        while ((m & 1u) == 1u) {
            bits += 1;
            m >>= 1;
        }
    }

    *shift_out = shift;
    *bits_out = bits;
}

static uint8_t tlbmp__scale_bits_to_u8(uint32_t v, int bits)
{
    uint8_t out;
    if (bits <= 0) {
        out = 0u;
    } else if (bits >= 8) {
        out = (uint8_t)(v & 0xFFu);
    } else {
        uint32_t maxv;
        uint32_t num;
        maxv = (1u << (uint32_t)bits) - 1u;
        num = (v * 255u) + (maxv / 2u);
        out = (uint8_t)(num / maxv);
    }
    return out;
}

static void tlbmp__write_px(void *dst, int fmt, uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
    uint8_t *p;
    p = (uint8_t *)dst;

    if (fmt == TLBMP_OUT_RGBA32) {
        p[0] = r;
        p[1] = g;
        p[2] = b;
        p[3] = a;
    } else if (fmt == TLBMP_OUT_BGRA32) {
        p[0] = b;
        p[1] = g;
        p[2] = r;
        p[3] = a;
    } else if (fmt == TLBMP_OUT_RGB24) {
        p[0] = r;
        p[1] = g;
        p[2] = b;
    } else if (fmt == TLBMP_OUT_BGR24) {
        p[0] = b;
        p[1] = g;
        p[2] = r;
    } else if (fmt == TLBMP_OUT_RGB565) {
        // 565 ... RRRRRGGGGGGBBBBB
        uint16_t v;
        v = (uint16_t)(((uint16_t)(r >> 3) << 11)
          | ((uint16_t)(g >> 2) << 5)
          | ((uint16_t)(b >> 3) << 0));
        tlbmp__w16le(p, v);
    }
}

static void tlbmp__read_px_from_input(const void *src, int fmt, uint8_t *r, uint8_t *g, uint8_t *b, uint8_t *a)
{
    const uint8_t *p;
    p = (const uint8_t *)src;

    if (fmt == TLBMP_IN_RGBA32) {
        *r = p[0];
        *g = p[1];
        *b = p[2];
        *a = p[3];
    } else if (fmt == TLBMP_IN_BGRA32) {
        *b = p[0];
        *g = p[1];
        *r = p[2];
        *a = p[3];
    } else if (fmt == TLBMP_IN_RGB24) {
        *r = p[0];
        *g = p[1];
        *b = p[2];
        *a = 255u;
    } else if (fmt == TLBMP_IN_BGR24) {
        *b = p[0];
        *g = p[1];
        *r = p[2];
        *a = 255u;
    } else if (fmt == TLBMP_IN_RGB565) {
        uint16_t v;
        uint8_t rr;
        uint8_t gg;
        uint8_t bb;
        v = tlbmp__u16le(p);
        rr = (uint8_t)((v >> 11) & 0x1Fu);
        gg = (uint8_t)((v >> 5) & 0x3Fu);
        bb = (uint8_t)((v >> 0) & 0x1Fu);
        *r = tlbmp__scale_bits_to_u8(rr, 5);
        *g = tlbmp__scale_bits_to_u8(gg, 6);
        *b = tlbmp__scale_bits_to_u8(bb, 5);
        *a = 255u;
    } else {
        *r = 0u;
        *g = 0u;
        *b = 0u;
        *a = 255u;
    }
}

// PUBLIC HELPERS

size_t tlbmp_bytes_per_pixel(int fmt)
{
    size_t bpp;
    bpp = 0u;

    if (fmt == TLBMP_OUT_RGBA32) {
        bpp = 4u;
    } else if (fmt == TLBMP_OUT_BGRA32) {
        bpp = 4u;
    } else if (fmt == TLBMP_OUT_RGB24) {
        bpp = 3u;
    } else if (fmt == TLBMP_OUT_BGR24) {
        bpp = 3u;
    } else if (fmt == TLBMP_OUT_RGB565) {
        bpp = 2u;
    }

    return bpp;
}

size_t tlbmp_tight_stride(int width, int fmt)
{
    size_t stride;
    size_t bpp;
    stride = 0u;
    bpp = tlbmp_bytes_per_pixel(fmt);
    if (width > 0) {
        stride = (size_t)width * bpp;
    }
    return stride;
}

// HEADER PARSING

int tlbmp_get_info(const void *bmp, size_t bmp_size, tlbmp_info *out_info)
{
    int rc;
    const uint8_t *p;
    uint32_t dib;
    int32_t w;
    int32_t h;
    uint16_t planes;
    uint16_t bpp;
    uint32_t comp;
    uint32_t offbits;
    uint32_t clr_used;
    int top_down;

    uint32_t r_mask;
    uint32_t g_mask;
    uint32_t b_mask;
    uint32_t a_mask;

    rc = TLBMP_OK;
    p = (const uint8_t *)bmp;

    dib = 0u;
    w = 0;
    h = 0;
    planes = 0u;
    bpp = 0u;
    comp = 0u;
    offbits = 0u;
    clr_used = 0u;
    top_down = 0;

    r_mask = 0u;
    g_mask = 0u;
    b_mask = 0u;
    a_mask = 0u;

    if (out_info == (tlbmp_info *)0) {
        rc = TLBMP_BAD_PARAM;
        goto done;
    }

    // ZERO OUT ... SAFE DEFAULTS
    out_info->width = 0;
    out_info->height = 0;
    out_info->bpp = 0u;
    out_info->compression = 0u;
    out_info->dib_size = 0u;
    out_info->data_offset = 0u;
    out_info->colors_used = 0u;
    out_info->top_down = 0;
    out_info->r_mask = 0u;
    out_info->g_mask = 0u;
    out_info->b_mask = 0u;
    out_info->a_mask = 0u;

    if (bmp == (const void *)0) {
        rc = TLBMP_BAD_PARAM;
        goto done;
    }

    // NEED FILE HEADER AND MIN DIB SIZE FIELD
    if (bmp_size < 18u) {
        rc = TLBMP_TRUNCATED;
        goto done;
    }

    // MAGIC BM ... 0x4D42
    if (!(p[0] == 0x42u && p[1] == 0x4Du)) {
        rc = TLBMP_NOT_BMP;
        goto done;
    }

    offbits = tlbmp__u32le(p + 10u);
    dib = tlbmp__u32le(p + 14u);

    if (dib < 12u) {
        rc = TLBMP_CORRUPT;
        goto done;
    }

    // CHECK DIB RANGE
    if (!tlbmp__range_ok(14u, (size_t)dib, bmp_size)) {
        rc = TLBMP_TRUNCATED;
        goto done;
    }

    // BITMAPCOREHEADER ... SIZE 12
    if (dib == 12u) {
        if (!tlbmp__range_ok(14u, 12u, bmp_size)) {
            rc = TLBMP_TRUNCATED;
            goto done;
        }
        w = (int32_t)tlbmp__u16le(p + 18u);
        h = (int32_t)tlbmp__u16le(p + 20u);
        planes = tlbmp__u16le(p + 22u);
        bpp = tlbmp__u16le(p + 24u);
        comp = TLBMP__BI_RGB;
        clr_used = 0u;
    } else {
        // BITMAPINFOHEADER AND LATER ... SIZE 40+
        if (!tlbmp__range_ok(14u, 40u, bmp_size)) {
            rc = TLBMP_TRUNCATED;
            goto done;
        }
        w = tlbmp__i32le(p + 18u);
        h = tlbmp__i32le(p + 22u);
        planes = tlbmp__u16le(p + 26u);
        bpp = tlbmp__u16le(p + 28u);
        comp = tlbmp__u32le(p + 30u);
        clr_used = tlbmp__u32le(p + 46u);

        // READ BITFIELDS MASKS ... ALWAYS START AT BYTE 40 OF DIB
        // ... FOR DIB SIZE 40 MASKS ARE STORED AFTER HEADER
        // ... FOR DIB SIZE 52+ MASKS ARE INSIDE THE HEADER
        if (comp == TLBMP__BI_BITFIELDS || comp == TLBMP__BI_ALPHABITFIELDS) {
            size_t mask_off;
            mask_off = 14u + 40u;

            if (!tlbmp__range_ok(mask_off, 12u, bmp_size)) {
                rc = TLBMP_TRUNCATED;
                goto done;
            }

            r_mask = tlbmp__u32le(p + mask_off + 0u);
            g_mask = tlbmp__u32le(p + mask_off + 4u);
            b_mask = tlbmp__u32le(p + mask_off + 8u);
            a_mask = 0u;

            if (comp == TLBMP__BI_ALPHABITFIELDS) {
                if (!tlbmp__range_ok(mask_off, 16u, bmp_size)) {
                    rc = TLBMP_TRUNCATED;
                    goto done;
                }
                a_mask = tlbmp__u32le(p + mask_off + 12u);
            } else {
                // SOME DIB VARIANTS PROVIDE ALPHA MASK WITHOUT ALPHABITFIELDS
                if (dib >= 56u) {
                    if (tlbmp__range_ok(mask_off, 16u, bmp_size)) {
                        a_mask = tlbmp__u32le(p + mask_off + 12u);
                    }
                }
            }
        }
    }

    if (planes != 1u) {
        rc = TLBMP_UNSUPPORTED;
        goto done;
    }

    if (w <= 0) {
        rc = TLBMP_UNSUPPORTED;
        goto done;
    }

    if (h == 0) {
        rc = TLBMP_UNSUPPORTED;
        goto done;
    }

    if (h < 0) {
        top_down = 1;
    }

    if (!tlbmp__range_ok(0u, (size_t)offbits, bmp_size)) {
        rc = TLBMP_TRUNCATED;
        goto done;
    }

    // BASIC SANITY FOR BPP
    if (!(bpp == 1u || bpp == 4u || bpp == 8u || bpp == 16u || bpp == 24u || bpp == 32u)) {
        rc = TLBMP_UNSUPPORTED;
        goto done;
    }

    // COMPRESSION SANITY
    if (comp == TLBMP__BI_RGB) {
        // OK
    } else if (comp == TLBMP__BI_RLE8) {
        if (bpp != 8u) {
            rc = TLBMP_UNSUPPORTED;
            goto done;
        }
    } else if (comp == TLBMP__BI_RLE4) {
        if (bpp != 4u) {
            rc = TLBMP_UNSUPPORTED;
            goto done;
        }
    } else if (comp == TLBMP__BI_BITFIELDS || comp == TLBMP__BI_ALPHABITFIELDS) {
        if (!(bpp == 16u || bpp == 32u)) {
            rc = TLBMP_UNSUPPORTED;
            goto done;
        }
    } else {
        rc = TLBMP_UNSUPPORTED;
        goto done;
    }

    out_info->width = w;
    out_info->height = (int32_t)tlbmp__abs_u32_from_i32(h);
    out_info->bpp = bpp;
    out_info->compression = comp;
    out_info->dib_size = dib;
    out_info->data_offset = offbits;
    out_info->colors_used = clr_used;
    out_info->top_down = top_down;
    out_info->r_mask = r_mask;
    out_info->g_mask = g_mask;
    out_info->b_mask = b_mask;
    out_info->a_mask = a_mask;

done:
    return rc;
}

// PALETTE LOAD

static int tlbmp__load_palette(const uint8_t *bmp, size_t bmp_size, const tlbmp_info *info,
                               uint8_t *pal_rgba, size_t pal_cap, size_t *pal_len)
{
    int rc;
    size_t need_colors;
    size_t entry_size;
    size_t pal_off;
    size_t masks_len;
    size_t i;
    size_t want;
    uint32_t clr_used;

    rc = TLBMP_OK;
    need_colors = 0u;
    entry_size = 0u;
    pal_off = 0u;
    masks_len = 0u;
    i = 0u;
    want = 0u;
    clr_used = 0u;

    *pal_len = 0u;

    // ONLY FOR 1 4 8
    if (info->bpp == 1u) {
        need_colors = 2u;
    } else if (info->bpp == 4u) {
        need_colors = 16u;
    } else if (info->bpp == 8u) {
        need_colors = 256u;
    } else {
        goto done;
    }

    // CORE HEADER USES RGBTRIPLE ... 3 BYTES
    if (info->dib_size == 12u) {
        entry_size = 3u;
    } else {
        entry_size = 4u;
    }

    clr_used = info->colors_used;
    if (clr_used != 0u) {
        if ((size_t)clr_used < need_colors) {
            need_colors = (size_t)clr_used;
        }
        if (need_colors == 0u) {
            need_colors = 1u;
        }
    }

    // BITFIELDS MASKS MAY LIVE AFTER DIB ONLY WHEN DIB SIZE IS 40
    masks_len = 0u;
    if (info->dib_size == 40u) {
        if (info->compression == TLBMP__BI_BITFIELDS) {
            masks_len = 12u;
        } else if (info->compression == TLBMP__BI_ALPHABITFIELDS) {
            masks_len = 16u;
        }
    }

    pal_off = 14u + (size_t)info->dib_size + masks_len;
    want = need_colors * entry_size;

    if (pal_cap < need_colors * 4u) {
        rc = TLBMP_TOO_SMALL;
        goto done;
    }

    if (!tlbmp__range_ok(pal_off, want, bmp_size)) {
        rc = TLBMP_TRUNCATED;
        goto done;
    }

    i = 0u;
    while (i < need_colors) {
        const uint8_t *e;
        uint8_t b;
        uint8_t g;
        uint8_t r;
        uint8_t a;

        e = bmp + pal_off + i * entry_size;
        b = e[0];
        g = e[1];
        r = e[2];
        a = 255u;

        if (entry_size == 4u) {
            a = 255u;
        }

        pal_rgba[i * 4u + 0u] = r;
        pal_rgba[i * 4u + 1u] = g;
        pal_rgba[i * 4u + 2u] = b;
        pal_rgba[i * 4u + 3u] = a;

        i += 1u;
    }

    *pal_len = need_colors;

done:
    return rc;
}

// OUTPUT BUFFER CHECK

static int tlbmp__check_out(const tlbmp_info *info, void *out_pixels, size_t out_size,
                            int *out_stride_io, int out_fmt)
{
    int rc;
    size_t bpp;
    size_t tight;
    size_t stride;
    size_t need;

    rc = TLBMP_OK;

    if (out_pixels == (void *)0) {
        rc = TLBMP_BAD_PARAM;
        goto done;
    }

    bpp = tlbmp_bytes_per_pixel(out_fmt);
    if (bpp == 0u) {
        rc = TLBMP_BAD_PARAM;
        goto done;
    }

    tight = (size_t)info->width * bpp;
    if (*out_stride_io == 0) {
        stride = tight;
        *out_stride_io = (int)stride;
    } else {
        stride = (size_t)(*out_stride_io);
        if (stride < tight) {
            rc = TLBMP_TOO_SMALL;
            goto done;
        }
    }

    need = stride * (size_t)info->height;
    if (need > out_size) {
        rc = TLBMP_TOO_SMALL;
        goto done;
    }

done:
    return rc;
}

// DECODE HELPERS ... UNCOMPRESSED

static int tlbmp__decode_rgb(const uint8_t *bmp, size_t bmp_size, const tlbmp_info *info,
                             const uint8_t *pal_rgba, size_t pal_len,
                             uint8_t *out_pixels, size_t out_size, int out_stride, int out_fmt)
{
    int rc;
    size_t src_stride;
    size_t x;
    size_t y;
    const uint8_t *pix0;
    size_t off;
    uint32_t h;
    int32_t w;
    uint16_t bpp;
    size_t out_bpp;

    rc = TLBMP_OK;

    (void)out_size;

    out_bpp = tlbmp_bytes_per_pixel(out_fmt);

    w = info->width;
    h = (uint32_t)info->height;
    bpp = info->bpp;

    src_stride = tlbmp__src_row_stride_bits(w, bpp);

    off = (size_t)info->data_offset;
    if (!tlbmp__range_ok(off, src_stride * (size_t)h, bmp_size)) {
        rc = TLBMP_TRUNCATED;
        goto done;
    }

    pix0 = bmp + off;

    y = 0u;
    while (y < (size_t)h) {
        size_t sy;
        const uint8_t *row;
        uint8_t *dst_row;

        if (info->top_down) {
            sy = y;
        } else {
            sy = (size_t)h - 1u - y;
        }

        row = pix0 + sy * src_stride;
        dst_row = out_pixels + y * (size_t)out_stride;

        x = 0u;
        while (x < (size_t)w) {
            uint8_t r;
            uint8_t g;
            uint8_t b;
            uint8_t a;

            r = 0u;
            g = 0u;
            b = 0u;
            a = 255u;

            if (bpp == 24u) {
                const uint8_t *s;
                s = row + x * 3u;
                b = s[0];
                g = s[1];
                r = s[2];
            } else if (bpp == 32u) {
                const uint8_t *s;
                s = row + x * 4u;
                b = s[0];
                g = s[1];
                r = s[2];
                a = s[3];
            } else if (bpp == 8u) {
                uint8_t idx;
                idx = row[x];
                if ((size_t)idx < pal_len) {
                    const uint8_t *pe;
                    pe = pal_rgba + (size_t)idx * 4u;
                    r = pe[0];
                    g = pe[1];
                    b = pe[2];
                    a = pe[3];
                } else {
                    rc = TLBMP_CORRUPT;
                    goto done;
                }
            } else if (bpp == 4u) {
                // HIGH NIBBLE IS LEFT PIXEL
                uint8_t bytev;
                uint8_t idx;
                bytev = row[x >> 1];
                if ((x & 1u) == 0u) {
                    idx = (uint8_t)(bytev >> 4);
                } else {
                    idx = (uint8_t)(bytev & 0x0Fu);
                }
                if ((size_t)idx < pal_len) {
                    const uint8_t *pe;
                    pe = pal_rgba + (size_t)idx * 4u;
                    r = pe[0];
                    g = pe[1];
                    b = pe[2];
                    a = pe[3];
                } else {
                    rc = TLBMP_CORRUPT;
                    goto done;
                }
            } else if (bpp == 1u) {
                uint8_t bytev;
                uint8_t idx;
                bytev = row[x >> 3];
                idx = (uint8_t)((bytev >> (7u - (uint8_t)(x & 7u))) & 1u);
                if ((size_t)idx < pal_len) {
                    const uint8_t *pe;
                    pe = pal_rgba + (size_t)idx * 4u;
                    r = pe[0];
                    g = pe[1];
                    b = pe[2];
                    a = pe[3];
                } else {
                    rc = TLBMP_CORRUPT;
                    goto done;
                }
            } else if (bpp == 16u) {
                uint16_t v;
                uint32_t rv;
                uint32_t gv;
                uint32_t bv;

                v = tlbmp__u16le(row + x * 2u);

                // DEFAULT 555 FOR BI_RGB ... 0x7C00 0x03E0 0x001F
                rv = (uint32_t)((v & 0x7C00u) >> 10);
                gv = (uint32_t)((v & 0x03E0u) >> 5);
                bv = (uint32_t)((v & 0x001Fu) >> 0);
                r = tlbmp__scale_bits_to_u8(rv, 5);
                g = tlbmp__scale_bits_to_u8(gv, 5);
                b = tlbmp__scale_bits_to_u8(bv, 5);
                a = 255u;
            }

            tlbmp__write_px(dst_row + x * out_bpp, out_fmt, r, g, b, a);

            x += 1u;
        }

        y += 1u;
    }

done:
    return rc;
}

// DECODE HELPERS ... BITFIELDS

static int tlbmp__decode_bitfields(const uint8_t *bmp, size_t bmp_size, const tlbmp_info *info,
                                   uint8_t *out_pixels, int out_stride, int out_fmt)
{
    int rc;
    size_t src_stride;
    size_t x;
    size_t y;
    const uint8_t *pix0;
    size_t off;
    uint32_t h;
    int32_t w;
    uint16_t bpp;

    uint32_t rm;
    uint32_t gm;
    uint32_t bm;
    uint32_t am;
    int r_shift;
    int g_shift;
    int b_shift;
    int a_shift;
    int r_bits;
    int g_bits;
    int b_bits;
    int a_bits;
    size_t out_bpp;

    rc = TLBMP_OK;

    out_bpp = tlbmp_bytes_per_pixel(out_fmt);

    w = info->width;
    h = (uint32_t)info->height;
    bpp = info->bpp;

    rm = info->r_mask;
    gm = info->g_mask;
    bm = info->b_mask;
    am = info->a_mask;

    if (rm == 0u || gm == 0u || bm == 0u) {
        // FALLBACK DEFAULTS
        if (bpp == 16u) {
            rm = 0xF800u;
            gm = 0x07E0u;
            bm = 0x001Fu;
            am = 0u;
        } else {
            rm = 0x00FF0000u;
            gm = 0x0000FF00u;
            bm = 0x000000FFu;
            am = 0xFF000000u;
        }
    }

    tlbmp__mask_info(rm, &r_shift, &r_bits);
    tlbmp__mask_info(gm, &g_shift, &g_bits);
    tlbmp__mask_info(bm, &b_shift, &b_bits);
    tlbmp__mask_info(am, &a_shift, &a_bits);

    src_stride = tlbmp__src_row_stride_bits(w, bpp);

    off = (size_t)info->data_offset;
    if (!tlbmp__range_ok(off, src_stride * (size_t)h, bmp_size)) {
        rc = TLBMP_TRUNCATED;
        goto done;
    }

    pix0 = bmp + off;

    y = 0u;
    while (y < (size_t)h) {
        size_t sy;
        const uint8_t *row;
        uint8_t *dst_row;

        if (info->top_down) {
            sy = y;
        } else {
            sy = (size_t)h - 1u - y;
        }

        row = pix0 + sy * src_stride;
        dst_row = out_pixels + y * (size_t)out_stride;

        x = 0u;
        while (x < (size_t)w) {
            uint32_t v;
            uint8_t r;
            uint8_t g;
            uint8_t b;
            uint8_t a;

            if (bpp == 16u) {
                v = (uint32_t)tlbmp__u16le(row + x * 2u);
            } else {
                v = tlbmp__u32le(row + x * 4u);
            }

            r = tlbmp__scale_bits_to_u8((v & rm) >> (uint32_t)r_shift, r_bits);
            g = tlbmp__scale_bits_to_u8((v & gm) >> (uint32_t)g_shift, g_bits);
            b = tlbmp__scale_bits_to_u8((v & bm) >> (uint32_t)b_shift, b_bits);

            if (am != 0u && a_bits > 0) {
                a = tlbmp__scale_bits_to_u8((v & am) >> (uint32_t)a_shift, a_bits);
            } else {
                a = 255u;
            }

            tlbmp__write_px(dst_row + x * out_bpp, out_fmt, r, g, b, a);

            x += 1u;
        }

        y += 1u;
    }

done:
    return rc;
}

// DECODE HELPERS ... RLE8

static int tlbmp__decode_rle8(const uint8_t *bmp, size_t bmp_size, const tlbmp_info *info,
                              const uint8_t *pal_rgba, size_t pal_len,
                              uint8_t *out_pixels, int out_stride, int out_fmt)
{
    int rc;
    size_t off;
    size_t i;
    size_t end;
    size_t x;
    size_t y;
    size_t w;
    size_t h;
    int done_flag;
    size_t out_bpp;

    rc = TLBMP_OK;

    out_bpp = tlbmp_bytes_per_pixel(out_fmt);

    off = (size_t)info->data_offset;
    if (off >= bmp_size) {
        rc = TLBMP_TRUNCATED;
        goto done;
    }

    i = off;
    end = bmp_size;

    x = 0u;
    y = 0u;
    w = (size_t)info->width;
    h = (size_t)info->height;
    done_flag = 0;

    while (i < end && done_flag == 0) {
        uint8_t count;
        uint8_t val;

        if (!tlbmp__range_ok(i, 2u, bmp_size)) {
            rc = TLBMP_TRUNCATED;
            goto done;
        }

        count = bmp[i + 0u];
        val = bmp[i + 1u];
        i += 2u;

        if (count != 0u) {
            // ENCODED RUN
            size_t run;
            run = (size_t)count;
            while (run > 0u) {
                if (x >= w || y >= h) {
                    rc = TLBMP_CORRUPT;
                    goto done;
                }
                if ((size_t)val < pal_len) {
                    const uint8_t *pe;
                    uint8_t r;
                    uint8_t g;
                    uint8_t b;
                    uint8_t a;
                    size_t oy;
                    uint8_t *dst_row;

                    pe = pal_rgba + (size_t)val * 4u;
                    r = pe[0];
                    g = pe[1];
                    b = pe[2];
                    a = pe[3];

                    if (info->top_down) {
                        oy = y;
                    } else {
                        oy = h - 1u - y;
                    }

                    dst_row = out_pixels + oy * (size_t)out_stride;
                    tlbmp__write_px(dst_row + x * out_bpp, out_fmt, r, g, b, a);
                } else {
                    rc = TLBMP_CORRUPT;
                    goto done;
                }

                x += 1u;
                run -= 1u;
            }
        } else {
            // ESCAPE
            if (val == 0u) {
                // EOL
                x = 0u;
                y += 1u;
            } else if (val == 1u) {
                // EOB
                done_flag = 1;
            } else if (val == 2u) {
                // DELTA
                uint8_t dx;
                uint8_t dy;
                if (!tlbmp__range_ok(i, 2u, bmp_size)) {
                    rc = TLBMP_TRUNCATED;
                    goto done;
                }
                dx = bmp[i + 0u];
                dy = bmp[i + 1u];
                i += 2u;
                x += (size_t)dx;
                y += (size_t)dy;
            } else {
                // ABSOLUTE ... val IS COUNT
                size_t n;
                n = (size_t)val;
                if (!tlbmp__range_ok(i, n, bmp_size)) {
                    rc = TLBMP_TRUNCATED;
                    goto done;
                }
                while (n > 0u) {
                    uint8_t idx;
                    idx = bmp[i];
                    i += 1u;

                    if (x >= w || y >= h) {
                        rc = TLBMP_CORRUPT;
                        goto done;
                    }
                    if ((size_t)idx < pal_len) {
                        const uint8_t *pe;
                        uint8_t r;
                        uint8_t g;
                        uint8_t b;
                        uint8_t a;
                        size_t oy;
                        uint8_t *dst_row;

                        pe = pal_rgba + (size_t)idx * 4u;
                        r = pe[0];
                        g = pe[1];
                        b = pe[2];
                        a = pe[3];

                        if (info->top_down) {
                            oy = y;
                        } else {
                            oy = h - 1u - y;
                        }

                        dst_row = out_pixels + oy * (size_t)out_stride;
                        tlbmp__write_px(dst_row + x * out_bpp, out_fmt, r, g, b, a);
                    } else {
                        rc = TLBMP_CORRUPT;
                        goto done;
                    }

                    x += 1u;
                    n -= 1u;
                }

                // PAD TO EVEN BYTE COUNT
                if ((val & 1u) == 1u) {
                    if (!tlbmp__range_ok(i, 1u, bmp_size)) {
                        rc = TLBMP_TRUNCATED;
                        goto done;
                    }
                    i += 1u;
                }
            }
        }
    }

    if (done_flag == 0) {
        // NO EXPLICIT EOB ... ACCEPT ONLY IF WE FILLED HEIGHT
        if (y < h) {
            // PARTIAL RLE STREAM
        }
    }

done:
    return rc;
}

// DECODE HELPERS ... RLE4

static int tlbmp__decode_rle4(const uint8_t *bmp, size_t bmp_size, const tlbmp_info *info,
                              const uint8_t *pal_rgba, size_t pal_len,
                              uint8_t *out_pixels, int out_stride, int out_fmt)
{
    int rc;
    size_t off;
    size_t i;
    size_t end;
    size_t x;
    size_t y;
    size_t w;
    size_t h;
    int done_flag;
    size_t out_bpp;

    rc = TLBMP_OK;

    out_bpp = tlbmp_bytes_per_pixel(out_fmt);

    off = (size_t)info->data_offset;
    if (off >= bmp_size) {
        rc = TLBMP_TRUNCATED;
        goto done;
    }

    i = off;
    end = bmp_size;

    x = 0u;
    y = 0u;
    w = (size_t)info->width;
    h = (size_t)info->height;
    done_flag = 0;

    while (i < end && done_flag == 0) {
        uint8_t count;
        uint8_t val;

        if (!tlbmp__range_ok(i, 2u, bmp_size)) {
            rc = TLBMP_TRUNCATED;
            goto done;
        }

        count = bmp[i + 0u];
        val = bmp[i + 1u];
        i += 2u;

        if (count != 0u) {
            // ENCODED RUN ... val HAS TWO NIBBLES
            size_t run;
            uint8_t hi;
            uint8_t lo;
            int flip;

            run = (size_t)count;
            hi = (uint8_t)(val >> 4);
            lo = (uint8_t)(val & 0x0Fu);
            flip = 0;

            while (run > 0u) {
                uint8_t idx;
                if (flip == 0) {
                    idx = hi;
                    flip = 1;
                } else {
                    idx = lo;
                    flip = 0;
                }

                if (x >= w || y >= h) {
                    rc = TLBMP_CORRUPT;
                    goto done;
                }

                if ((size_t)idx < pal_len) {
                    const uint8_t *pe;
                    uint8_t r;
                    uint8_t g;
                    uint8_t b;
                    uint8_t a;
                    size_t oy;
                    uint8_t *dst_row;

                    pe = pal_rgba + (size_t)idx * 4u;
                    r = pe[0];
                    g = pe[1];
                    b = pe[2];
                    a = pe[3];

                    if (info->top_down) {
                        oy = y;
                    } else {
                        oy = h - 1u - y;
                    }

                    dst_row = out_pixels + oy * (size_t)out_stride;
                    tlbmp__write_px(dst_row + x * out_bpp, out_fmt, r, g, b, a);
                } else {
                    rc = TLBMP_CORRUPT;
                    goto done;
                }

                x += 1u;
                run -= 1u;
            }
        } else {
            // ESCAPE
            if (val == 0u) {
                // EOL
                x = 0u;
                y += 1u;
            } else if (val == 1u) {
                // EOB
                done_flag = 1;
            } else if (val == 2u) {
                // DELTA
                uint8_t dx;
                uint8_t dy;
                if (!tlbmp__range_ok(i, 2u, bmp_size)) {
                    rc = TLBMP_TRUNCATED;
                    goto done;
                }
                dx = bmp[i + 0u];
                dy = bmp[i + 1u];
                i += 2u;
                x += (size_t)dx;
                y += (size_t)dy;
            } else {
                // ABSOLUTE ... val IS PIXEL COUNT
                size_t n;
                size_t bytes;
                size_t k;
                n = (size_t)val;
                bytes = (n + 1u) / 2u;

                if (!tlbmp__range_ok(i, bytes, bmp_size)) {
                    rc = TLBMP_TRUNCATED;
                    goto done;
                }

                k = 0u;
                while (k < n) {
                    uint8_t bytev;
                    uint8_t idx;
                    bytev = bmp[i + (k >> 1)];
                    if ((k & 1u) == 0u) {
                        idx = (uint8_t)(bytev >> 4);
                    } else {
                        idx = (uint8_t)(bytev & 0x0Fu);
                    }

                    if (x >= w || y >= h) {
                        rc = TLBMP_CORRUPT;
                        goto done;
                    }

                    if ((size_t)idx < pal_len) {
                        const uint8_t *pe;
                        uint8_t r;
                        uint8_t g;
                        uint8_t b;
                        uint8_t a;
                        size_t oy;
                        uint8_t *dst_row;

                        pe = pal_rgba + (size_t)idx * 4u;
                        r = pe[0];
                        g = pe[1];
                        b = pe[2];
                        a = pe[3];

                        if (info->top_down) {
                            oy = y;
                        } else {
                            oy = h - 1u - y;
                        }

                        dst_row = out_pixels + oy * (size_t)out_stride;
                        tlbmp__write_px(dst_row + x * out_bpp, out_fmt, r, g, b, a);
                    } else {
                        rc = TLBMP_CORRUPT;
                        goto done;
                    }

                    x += 1u;
                    k += 1u;
                }

                i += bytes;

                // PAD TO WORD ... ABSOLUTE DATA IS WORD ALIGNED
                if ((bytes & 1u) == 1u) {
                    if (!tlbmp__range_ok(i, 1u, bmp_size)) {
                        rc = TLBMP_TRUNCATED;
                        goto done;
                    }
                    i += 1u;
                }
            }
        }
    }

done:
    return rc;
}


// FAST PATHS
// ... COMMON CASES WITHOUT PALETTE OR MASKS
// ... SPEED AND ENERGY ... SMALL EXTRA CODE

static int tlbmp__decode_rgb_fast_common(const uint8_t *bmp, size_t bmp_size, const tlbmp_info *info,
                                        uint8_t *out_pixels, int out_stride, int out_fmt)
{
    int rc;
    size_t src_stride;
    size_t y;
    size_t h;
    size_t w;
    size_t off;
    const uint8_t *pix0;
    size_t out_bpp;

    rc = TLBMP_OK;

    out_bpp = tlbmp_bytes_per_pixel(out_fmt);
    if (out_bpp == 0u) {
        rc = TLBMP_BAD_PARAM;
        goto done;
    }

    w = (size_t)info->width;
    h = (size_t)info->height;
    src_stride = tlbmp__src_row_stride_bits(info->width, info->bpp);

    off = (size_t)info->data_offset;
    if (!tlbmp__range_ok(off, src_stride * h, bmp_size)) {
        rc = TLBMP_TRUNCATED;
        goto done;
    }

    pix0 = bmp + off;

    if (info->bpp == 24u) {
        y = 0u;
        while (y < h) {
            size_t sy;
            const uint8_t *row;
            uint8_t *dst_row;

            if (info->top_down) {
                sy = y;
            } else {
                sy = h - 1u - y;
            }

            row = pix0 + sy * src_stride;
            dst_row = out_pixels + y * (size_t)out_stride;

            if (out_fmt == TLBMP_OUT_BGR24) {
                size_t n;
                size_t i;
                n = w * 3u;
                i = 0u;
                while (i < n) {
                    dst_row[i] = row[i];
                    i += 1u;
                }
            } else if (out_fmt == TLBMP_OUT_RGB24) {
                size_t x;
                x = 0u;
                while (x < w) {
                    const uint8_t *s;
                    uint8_t *d;
                    s = row + x * 3u;
                    d = dst_row + x * 3u;
                    d[0] = s[2];
                    d[1] = s[1];
                    d[2] = s[0];
                    x += 1u;
                }
            } else {
                size_t x;
                x = 0u;
                while (x < w) {
                    const uint8_t *s;
                    uint8_t b;
                    uint8_t g;
                    uint8_t r;
                    s = row + x * 3u;
                    b = s[0];
                    g = s[1];
                    r = s[2];
                    tlbmp__write_px(dst_row + x * out_bpp, out_fmt, r, g, b, 255u);
                    x += 1u;
                }
            }

            y += 1u;
        }
        goto done;
    }

    if (info->bpp == 32u) {
        y = 0u;
        while (y < h) {
            size_t sy;
            const uint8_t *row;
            uint8_t *dst_row;

            if (info->top_down) {
                sy = y;
            } else {
                sy = h - 1u - y;
            }

            row = pix0 + sy * src_stride;
            dst_row = out_pixels + y * (size_t)out_stride;

            if (out_fmt == TLBMP_OUT_BGRA32) {
                size_t n;
                size_t i;
                n = w * 4u;
                i = 0u;
                while (i < n) {
                    dst_row[i] = row[i];
                    i += 1u;
                }
            } else if (out_fmt == TLBMP_OUT_RGBA32) {
                size_t x;
                x = 0u;
                while (x < w) {
                    const uint8_t *s;
                    uint8_t *d;
                    s = row + x * 4u;
                    d = dst_row + x * 4u;
                    d[0] = s[2];
                    d[1] = s[1];
                    d[2] = s[0];
                    d[3] = s[3];
                    x += 1u;
                }
            } else {
                size_t x;
                x = 0u;
                while (x < w) {
                    const uint8_t *s;
                    uint8_t b;
                    uint8_t g;
                    uint8_t r;
                    uint8_t a;
                    s = row + x * 4u;
                    b = s[0];
                    g = s[1];
                    r = s[2];
                    a = s[3];
                    tlbmp__write_px(dst_row + x * out_bpp, out_fmt, r, g, b, a);
                    x += 1u;
                }
            }

            y += 1u;
        }
        goto done;
    }

    rc = TLBMP_UNSUPPORTED;

done:
    return rc;
}

// PUBLIC DECODE

int tlbmp_decode(const void *bmp, size_t bmp_size,
                 void *out_pixels, size_t out_size,
                 int out_stride, int out_fmt)
{
    int rc;
    tlbmp_info info;

    uint8_t palette[256u * 4u];
    size_t pal_len;

    rc = TLBMP_OK;
    pal_len = 0u;

    // PARSE
    rc = tlbmp_get_info(bmp, bmp_size, &info);
    if (rc != TLBMP_OK) {
        goto done;
    }

    // CHECK OUT
    rc = tlbmp__check_out(&info, out_pixels, out_size, &out_stride, out_fmt);
    if (rc != TLBMP_OK) {
        goto done;
    }

    // LOAD PALETTE IF NEEDED
    if (info.bpp == 1u || info.bpp == 4u || info.bpp == 8u) {
        rc = tlbmp__load_palette((const uint8_t *)bmp, bmp_size, &info, palette, sizeof(palette), &pal_len);
        if (rc != TLBMP_OK) {
            goto done;
        }
    }

    // DISPATCH
    if (info.compression == TLBMP__BI_RGB) {
        // FAST PATH ... 24 AND 32 WITHOUT PALETTE
        if (info.bpp == 24u || info.bpp == 32u) {
            rc = tlbmp__decode_rgb_fast_common((const uint8_t *)bmp, bmp_size, &info,
                                           (uint8_t *)out_pixels, out_stride, out_fmt);
            if (rc != TLBMP_OK) {
                rc = tlbmp__decode_rgb((const uint8_t *)bmp, bmp_size, &info, palette, pal_len,
                                       (uint8_t *)out_pixels, out_size, out_stride, out_fmt);
            }
        } else {
            rc = tlbmp__decode_rgb((const uint8_t *)bmp, bmp_size, &info, palette, pal_len,
                                   (uint8_t *)out_pixels, out_size, out_stride, out_fmt);
        }
(const uint8_t *)bmp, bmp_size, &info, palette, pal_len,
                               (uint8_t *)out_pixels, out_size, out_stride, out_fmt);
    } else if (info.compression == TLBMP__BI_BITFIELDS || info.compression == TLBMP__BI_ALPHABITFIELDS) {
        rc = tlbmp__decode_bitfields((const uint8_t *)bmp, bmp_size, &info,
                                     (uint8_t *)out_pixels, out_stride, out_fmt);
    } else if (info.compression == TLBMP__BI_RLE8) {
        rc = tlbmp__decode_rle8((const uint8_t *)bmp, bmp_size, &info, palette, pal_len,
                                (uint8_t *)out_pixels, out_stride, out_fmt);
    } else if (info.compression == TLBMP__BI_RLE4) {
        rc = tlbmp__decode_rle4((const uint8_t *)bmp, bmp_size, &info, palette, pal_len,
                                (uint8_t *)out_pixels, out_stride, out_fmt);
    } else {
        rc = TLBMP_UNSUPPORTED;
    }

done:
    return rc;
}

// ENCODE HELPERS

static size_t tlbmp__bmp_row_stride_24(int width)
{
    size_t row;
    row = (size_t)width * 3u;
    row = tlbmp__align4(row);
    return row;
}

static size_t tlbmp__bmp_row_stride_32(int width)
{
    size_t row;
    row = (size_t)width * 4u;
    row = tlbmp__align4(row);
    return row;
}

size_t tlbmp_encode_bmp24_size(int width, int height)
{
    size_t sz;
    if (width <= 0 || height <= 0) {
        sz = 0u;
    } else {
        sz = 14u + 40u + tlbmp__bmp_row_stride_24(width) * (size_t)height;
    }
    return sz;
}

size_t tlbmp_encode_bmp32_size(int width, int height)
{
    size_t sz;
    if (width <= 0 || height <= 0) {
        sz = 0u;
    } else {
        sz = 14u + 40u + tlbmp__bmp_row_stride_32(width) * (size_t)height;
    }
    return sz;
}

static int tlbmp__encode_common(int width, int height, uint16_t bpp, uint32_t comp,
                                size_t row_stride, uint8_t *out_bmp, size_t out_size,
                                size_t *out_written)
{
    int rc;
    uint32_t offbits;
    uint32_t image_size;
    uint32_t file_size;

    rc = TLBMP_OK;

    if (out_written != (size_t *)0) {
        *out_written = 0u;
    }

    if (out_bmp == (uint8_t *)0) {
        rc = TLBMP_BAD_PARAM;
        goto done;
    }

    if (width <= 0 || height <= 0) {
        rc = TLBMP_BAD_PARAM;
        goto done;
    }

    offbits = 14u + 40u;
    image_size = (uint32_t)(row_stride * (size_t)height);
    file_size = offbits + image_size;

    if ((size_t)file_size > out_size) {
        rc = TLBMP_TOO_SMALL;
        goto done;
    }

    // FILE HEADER
    out_bmp[0] = 0x42u;
    out_bmp[1] = 0x4Du;
    tlbmp__w32le(out_bmp + 2u, file_size);
    tlbmp__w16le(out_bmp + 6u, 0u);
    tlbmp__w16le(out_bmp + 8u, 0u);
    tlbmp__w32le(out_bmp + 10u, offbits);

    // DIB HEADER ... BITMAPINFOHEADER
    tlbmp__w32le(out_bmp + 14u, 40u);
    tlbmp__w32le(out_bmp + 18u, (uint32_t)width);
    tlbmp__w32le(out_bmp + 22u, (uint32_t)height);
    tlbmp__w16le(out_bmp + 26u, 1u);
    tlbmp__w16le(out_bmp + 28u, bpp);
    tlbmp__w32le(out_bmp + 30u, comp);
    tlbmp__w32le(out_bmp + 34u, image_size);
    tlbmp__w32le(out_bmp + 38u, 2835u); // 72 DPI IN PIXELS PER METER
    tlbmp__w32le(out_bmp + 42u, 2835u); // 72 DPI IN PIXELS PER METER
    tlbmp__w32le(out_bmp + 46u, 0u);
    tlbmp__w32le(out_bmp + 50u, 0u);

    if (out_written != (size_t *)0) {
        *out_written = (size_t)file_size;
    }

done:
    return rc;
}

int tlbmp_encode_bmp24(const void *pixels, int width, int height,
                       int in_stride, int in_fmt,
                       void *out_bmp, size_t out_size,
                       size_t *out_written)
{
    int rc;
    const uint8_t *src;
    uint8_t *dst;
    size_t row_stride;
    size_t y;
    size_t x;
    size_t tight;
    size_t bpp_in;

    uint8_t rr;
    uint8_t gg;
    uint8_t bb;
    uint8_t aa;

    rc = TLBMP_OK;

    if (out_written != (size_t *)0) {
        *out_written = 0u;
    }

    if (pixels == (const void *)0) {
        rc = TLBMP_BAD_PARAM;
        goto done;
    }

    src = (const uint8_t *)pixels;
    dst = (uint8_t *)out_bmp;

    bpp_in = tlbmp_bytes_per_pixel(in_fmt);
    if (bpp_in == 0u) {
        rc = TLBMP_BAD_PARAM;
        goto done;
    }

    if (in_stride == 0) {
        tight = (size_t)width * bpp_in;
        in_stride = (int)tight;
    }

    row_stride = tlbmp__bmp_row_stride_24(width);

    rc = tlbmp__encode_common(width, height, 24u, TLBMP__BI_RGB, row_stride, dst, out_size, out_written);
    if (rc != TLBMP_OK) {
        goto done;
    }

    // PIXELS ... BMP EXPECTS BGR ... BOTTOM UP
    y = 0u;
    while (y < (size_t)height) {
        size_t sy;
        const uint8_t *src_row;
        uint8_t *dst_row;

        sy = (size_t)height - 1u - y;
        src_row = src + sy * (size_t)in_stride;
        dst_row = dst + (14u + 40u) + y * row_stride;

        // ZERO PADDING BYTES
        x = (size_t)width * 3u;
        while (x < row_stride) {
            dst_row[x] = 0u;
            x += 1u;
        }

        x = 0u;
        while (x < (size_t)width) {
            tlbmp__read_px_from_input(src_row + x * bpp_in, in_fmt, &rr, &gg, &bb, &aa);
            (void)aa;
            dst_row[x * 3u + 0u] = bb;
            dst_row[x * 3u + 1u] = gg;
            dst_row[x * 3u + 2u] = rr;
            x += 1u;
        }

        y += 1u;
    }

done:
    return rc;
}

int tlbmp_encode_bmp32(const void *pixels, int width, int height,
                       int in_stride, int in_fmt,
                       void *out_bmp, size_t out_size,
                       size_t *out_written)
{
    int rc;
    const uint8_t *src;
    uint8_t *dst;
    size_t row_stride;
    size_t y;
    size_t x;
    size_t tight;
    size_t bpp_in;

    uint8_t rr;
    uint8_t gg;
    uint8_t bb;
    uint8_t aa;

    rc = TLBMP_OK;

    if (out_written != (size_t *)0) {
        *out_written = 0u;
    }

    if (pixels == (const void *)0) {
        rc = TLBMP_BAD_PARAM;
        goto done;
    }

    src = (const uint8_t *)pixels;
    dst = (uint8_t *)out_bmp;

    bpp_in = tlbmp_bytes_per_pixel(in_fmt);
    if (bpp_in == 0u) {
        rc = TLBMP_BAD_PARAM;
        goto done;
    }

    if (in_stride == 0) {
        tight = (size_t)width * bpp_in;
        in_stride = (int)tight;
    }

    row_stride = tlbmp__bmp_row_stride_32(width);

    rc = tlbmp__encode_common(width, height, 32u, TLBMP__BI_RGB, row_stride, dst, out_size, out_written);
    if (rc != TLBMP_OK) {
        goto done;
    }

    // PIXELS ... BMP EXPECTS BGRA ... BOTTOM UP
    y = 0u;
    while (y < (size_t)height) {
        size_t sy;
        const uint8_t *src_row;
        uint8_t *dst_row;

        sy = (size_t)height - 1u - y;
        src_row = src + sy * (size_t)in_stride;
        dst_row = dst + (14u + 40u) + y * row_stride;

        // ZERO PADDING BYTES
        x = (size_t)width * 4u;
        while (x < row_stride) {
            dst_row[x] = 0u;
            x += 1u;
        }

        x = 0u;
        while (x < (size_t)width) {
            tlbmp__read_px_from_input(src_row + x * bpp_in, in_fmt, &rr, &gg, &bb, &aa);
            dst_row[x * 4u + 0u] = bb;
            dst_row[x * 4u + 1u] = gg;
            dst_row[x * 4u + 2u] = rr;
            dst_row[x * 4u + 3u] = aa;
            x += 1u;
        }

        y += 1u;
    }

done:
    return rc;
}

#endif // TURBOLIBBMP_IMPLEMENTATION
