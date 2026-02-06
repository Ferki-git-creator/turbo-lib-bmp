// TURBOLIBBMP_EMBEDDED.H
// TurboLibBMP 0.1.1
// Embedded streaming BMP decoder
// *IMPORTANT* no allocations, no stdio, no libc required
// Output is produced row by row via callback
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

#define TLBMP_VERSION "0.1.1"

#ifndef TURBOLIBBMP_EMBEDDED_H
#define TURBOLIBBMP_EMBEDDED_H 1


#ifndef TLBMP_U8
typedef unsigned char tlbmp_u8;
#else
typedef TLBMP_U8 tlbmp_u8;
#endif

#ifndef TLBMP_U16
typedef unsigned short tlbmp_u16;
#else
typedef TLBMP_U16 tlbmp_u16;
#endif

#ifndef TLBMP_U32
typedef unsigned int tlbmp_u32;
#else
typedef TLBMP_U32 tlbmp_u32;
#endif

#ifndef TLBMP_USIZE
typedef unsigned long tlbmp_usize;
#else
typedef TLBMP_USIZE tlbmp_usize;
#endif


#ifndef TLBMP_ASSERT
#define TLBMP_ASSERT(x) ((void)0)
#endif


#ifndef TLBMP_MEMCPY
#define TLBMP_MEMCPY(dst, src, n) tlbmp__memcpy((dst), (src), (n))
#endif

#ifndef TLBMP_MEMSET
#define TLBMP_MEMSET(dst, v, n) tlbmp__memset((dst), (v), (n))
#endif

#ifdef __cplusplus
extern "C" {
#endif


typedef enum tlbmp_rc {
    TLBMP_RC_OK = 0,
    TLBMP_RC_ERR = 1,
    TLBMP_RC_TRUNC = 2,
    TLBMP_RC_UNSUPPORTED = 3,
    TLBMP_RC_BAD_FORMAT = 4,
    TLBMP_RC_BAD_ARGS = 5
} tlbmp_rc;


typedef enum tlbmp_compression {
    TLBMP_BI_RGB = 0,
    TLBMP_BI_RLE8 = 1,
    TLBMP_BI_RLE4 = 2,
    TLBMP_BI_BITFIELDS = 3,
    TLBMP_BI_ALPHABITFIELDS = 6
} tlbmp_compression;


typedef enum tlbmp_pixel_format {
    TLBMP_FMT_RGB565 = 1,
    TLBMP_FMT_RGB24  = 2,
    TLBMP_FMT_BGR24  = 3,
    TLBMP_FMT_RGBA32 = 4,
    TLBMP_FMT_BGRA32 = 5
} tlbmp_pixel_format;


typedef struct tlbmp_info {
    int width;
    int height;
    int top_down;
    int bpp;
    int compression;
    tlbmp_u32 data_offset;
    tlbmp_u32 palette_offset;
    tlbmp_u32 palette_entries;
    tlbmp_u32 row_stride_src;
    tlbmp_u32 masks[4];
} tlbmp_info;


typedef int (*tlbmp_span_writer)(void *user, int y, const void *pixels, int count);


int tlbmp_get_info(const void *bmp, tlbmp_usize size, tlbmp_info *out_info);


int tlbmp_out_bpp(tlbmp_pixel_format fmt);



// CLIP STREAM DECODE
// ... DECODE ONLY RECT ... x0 x1 y0 y1 ... x1 y1 ARE EXCLUSIVE
// ... OUTPUT COUNT IS x1 - x0
// ... ESS ... LESS WORK AND LESS LCD IO

static void tlbmp__decode_row_24_clip(const tlbmp_u8 *src, int width,
                                     int x0, int x1,
                                     tlbmp_pixel_format fmt, tlbmp_u8 *dst)
{
    int x;
    int outbpp;
    tlbmp_u8 r;
    tlbmp_u8 g;
    tlbmp_u8 b;
    tlbmp_u8 a;

    (void)width;

    outbpp = tlbmp_out_bpp(fmt);
    x = x0;
    a = 0xFFu;

    while (x < x1) {
        b = src[(tlbmp_usize)x * 3u + 0u];
        g = src[(tlbmp_usize)x * 3u + 1u];
        r = src[(tlbmp_usize)x * 3u + 2u];
        tlbmp__write_px(dst + (tlbmp_usize)(x - x0) * (tlbmp_usize)outbpp, fmt, r, g, b, a);
        x++;
    }
}

static void tlbmp__decode_row_32_bgra_clip(const tlbmp_u8 *src, int width,
                                          int x0, int x1,
                                          tlbmp_pixel_format fmt, tlbmp_u8 *dst)
{
    int x;
    int outbpp;
    tlbmp_u8 r;
    tlbmp_u8 g;
    tlbmp_u8 b;
    tlbmp_u8 a;

    (void)width;

    outbpp = tlbmp_out_bpp(fmt);
    x = x0;

    while (x < x1) {
        b = src[(tlbmp_usize)x * 4u + 0u];
        g = src[(tlbmp_usize)x * 4u + 1u];
        r = src[(tlbmp_usize)x * 4u + 2u];
        a = src[(tlbmp_usize)x * 4u + 3u];
        tlbmp__write_px(dst + (tlbmp_usize)(x - x0) * (tlbmp_usize)outbpp, fmt, r, g, b, a);
        x++;
    }
}

static void tlbmp__decode_row_16_masks_clip(const tlbmp_u8 *src, int width,
                                           int x0, int x1,
                                           tlbmp_u32 mr, tlbmp_u32 mg, tlbmp_u32 mb, tlbmp_u32 ma,
                                           tlbmp_pixel_format fmt, tlbmp_u8 *dst)
{
    int x;
    int outbpp;
    int sr;
    int sg;
    int sb;
    int sa;
    int br;
    int bg;
    int bb;
    int ba;
    tlbmp_u16 v;
    tlbmp_u32 r;
    tlbmp_u32 g;
    tlbmp_u32 b;
    tlbmp_u32 a;

    (void)width;

    outbpp = tlbmp_out_bpp(fmt);
    sr = tlbmp__mask_shift(mr);
    sg = tlbmp__mask_shift(mg);
    sb = tlbmp__mask_shift(mb);
    sa = tlbmp__mask_shift(ma);

    br = tlbmp__mask_bits(mr);
    bg = tlbmp__mask_bits(mg);
    bb = tlbmp__mask_bits(mb);
    ba = tlbmp__mask_bits(ma);

    x = x0;
    while (x < x1) {
        v = tlbmp__le16(src + (tlbmp_usize)x * 2u);

        r = ((tlbmp_u32)v & mr) >> (tlbmp_u32)sr;
        g = ((tlbmp_u32)v & mg) >> (tlbmp_u32)sg;
        b = ((tlbmp_u32)v & mb) >> (tlbmp_u32)sb;
        a = 0xFFu;

        if (ma != 0u) {
            a = ((tlbmp_u32)v & ma) >> (tlbmp_u32)sa;
            a = (tlbmp_u32)tlbmp__scale_to_8(a, ba);
        }

        tlbmp__write_px(dst + (tlbmp_usize)(x - x0) * (tlbmp_usize)outbpp, fmt,
                        tlbmp__scale_to_8(r, br),
                        tlbmp__scale_to_8(g, bg),
                        tlbmp__scale_to_8(b, bb),
                        (tlbmp_u8)a);
        x++;
    }
}

static void tlbmp__decode_row_32_masks_clip(const tlbmp_u8 *src, int width,
                                           int x0, int x1,
                                           tlbmp_u32 mr, tlbmp_u32 mg, tlbmp_u32 mb, tlbmp_u32 ma,
                                           tlbmp_pixel_format fmt, tlbmp_u8 *dst)
{
    int x;
    int outbpp;
    int sr;
    int sg;
    int sb;
    int sa;
    int br;
    int bg;
    int bb;
    int ba;
    tlbmp_u32 v;
    tlbmp_u32 r;
    tlbmp_u32 g;
    tlbmp_u32 b;
    tlbmp_u32 a;

    (void)width;

    outbpp = tlbmp_out_bpp(fmt);
    sr = tlbmp__mask_shift(mr);
    sg = tlbmp__mask_shift(mg);
    sb = tlbmp__mask_shift(mb);
    sa = tlbmp__mask_shift(ma);

    br = tlbmp__mask_bits(mr);
    bg = tlbmp__mask_bits(mg);
    bb = tlbmp__mask_bits(mb);
    ba = tlbmp__mask_bits(ma);

    x = x0;
    while (x < x1) {
        v = tlbmp__le32(src + (tlbmp_usize)x * 4u);

        r = (v & mr) >> (tlbmp_u32)sr;
        g = (v & mg) >> (tlbmp_u32)sg;
        b = (v & mb) >> (tlbmp_u32)sb;

        a = 0xFFu;
        if (ma != 0u) {
            a = (v & ma) >> (tlbmp_u32)sa;
            a = (tlbmp_u32)tlbmp__scale_to_8(a, ba);
        }

        tlbmp__write_px(dst + (tlbmp_usize)(x - x0) * (tlbmp_usize)outbpp, fmt,
                        tlbmp__scale_to_8(r, br),
                        tlbmp__scale_to_8(g, bg),
                        tlbmp__scale_to_8(b, bb),
                        (tlbmp_u8)a);
        x++;
    }
}

static void tlbmp__decode_row_paletted_clip(const tlbmp_u8 *src, int width, int bpp,
                                           int x0, int x1,
                                           const tlbmp_u8 *bmp, tlbmp_u32 pal_off, tlbmp_u32 pal_n,
                                           tlbmp_pixel_format fmt, tlbmp_u8 *dst)
{
    int x;
    int outbpp;
    tlbmp_u8 r;
    tlbmp_u8 g;
    tlbmp_u8 b;
    tlbmp_u8 a;
    tlbmp_u32 idx;
    tlbmp_u8 byte;
    int shift;

    (void)width;

    outbpp = tlbmp_out_bpp(fmt);
    a = 0xFFu;

    if (bpp == 8) {
        x = x0;
        while (x < x1) {
            idx = (tlbmp_u32)src[x];
            if (idx >= pal_n) {
                idx = 0u;
            }
            tlbmp__pal_get(bmp, pal_off, idx, &r, &g, &b);
            tlbmp__write_px(dst + (tlbmp_usize)(x - x0) * (tlbmp_usize)outbpp, fmt, r, g, b, a);
            x++;
        }
    } else if (bpp == 4) {
        x = x0;
        while (x < x1) {
            byte = src[x >> 1];
            if ((x & 1) == 0) {
                idx = (tlbmp_u32)(byte >> 4);
            } else {
                idx = (tlbmp_u32)(byte & 0x0Fu);
            }
            if (idx >= pal_n) {
                idx = 0u;
            }
            tlbmp__pal_get(bmp, pal_off, idx, &r, &g, &b);
            tlbmp__write_px(dst + (tlbmp_usize)(x - x0) * (tlbmp_usize)outbpp, fmt, r, g, b, a);
            x++;
        }
    } else {
        x = x0;
        while (x < x1) {
            byte = src[x >> 3];
            shift = 7 - (x & 7);
            idx = (tlbmp_u32)((byte >> shift) & 1u);
            if (idx >= pal_n) {
                idx = 0u;
            }
            tlbmp__pal_get(bmp, pal_off, idx, &r, &g, &b);
            tlbmp__write_px(dst + (tlbmp_usize)(x - x0) * (tlbmp_usize)outbpp, fmt, r, g, b, a);
            x++;
        }
    }
}

int tlbmp_decode_stream_clip(const void *bmp, tlbmp_usize size,
                             tlbmp_pixel_format fmt,
                             int x0, int x1,
                             int y0, int y1,
                             tlbmp_span_writer writer, void *user,
                             void *scratch, tlbmp_usize scratch_bytes)
{
    const tlbmp_u8 *p;
    tlbmp_info info;
    int rc;
    int outbpp;
    tlbmp_u32 src_off;
    tlbmp_u32 src_row;
    int y;
    int y_src;
    tlbmp_u8 *out;
    const tlbmp_u8 *rowp;
    tlbmp_usize need;
    int span;

    rc = TLBMP_RC_ERR;
    p = (const tlbmp_u8 *)bmp;

    if ((bmp == 0) || (writer == 0) || (scratch == 0)) {
        rc = TLBMP_RC_BAD_ARGS;
        goto end;
    }

    outbpp = tlbmp_out_bpp(fmt);
    if (outbpp == 0) {
        rc = TLBMP_RC_BAD_ARGS;
        goto end;
    }

    rc = tlbmp_get_info(bmp, size, &info);
    if (rc != TLBMP_RC_OK) {
        goto end;
    }

    if (info.width < 0) {
        rc = TLBMP_RC_UNSUPPORTED;
        goto end;
    }

    if (x0 < 0) {
        x0 = 0;
    }
    if (y0 < 0) {
        y0 = 0;
    }
    if (x1 > info.width) {
        x1 = info.width;
    }
    if (y1 > info.height) {
        y1 = info.height;
    }
    if (x1 < x0) {
        x1 = x0;
    }
    if (y1 < y0) {
        y1 = y0;
    }

    span = x1 - x0;

    need = (tlbmp_usize)span * (tlbmp_usize)outbpp;
    if (scratch_bytes < need) {
        rc = TLBMP_RC_BAD_ARGS;
        goto end;
    }

    out = (tlbmp_u8 *)scratch;

    y = y0;
    while (y < y1) {
        if (info.top_down != 0) {
            y_src = y;
        } else {
            y_src = (info.height - 1) - y;
        }

        src_row = (tlbmp_u32)y_src;
        src_off = info.data_offset + src_row * info.row_stride_src;

        if (!tlbmp__range_ok(size, src_off, info.row_stride_src)) {
            rc = TLBMP_RC_TRUNC;
            goto end;
        }
        rowp = p + src_off;

        if (span == 0) {
            if (writer(user, y, out, 0) != 0) {
                rc = TLBMP_RC_ERR;
                goto end;
            }
            y++;
            goto next_row;
        }

        if (info.bpp <= 8) {
            tlbmp__decode_row_paletted_clip(rowp, info.width, info.bpp,
                                            x0, x1,
                                            p, info.palette_offset, info.palette_entries,
                                            fmt, out);
        } else if (info.bpp == 24) {
            tlbmp__decode_row_24_clip(rowp, info.width, x0, x1, fmt, out);
        } else if ((info.bpp == 32) && (info.compression == (int)TLBMP_BI_RGB)) {
            tlbmp__decode_row_32_bgra_clip(rowp, info.width, x0, x1, fmt, out);
        } else if (info.bpp == 16) {
            tlbmp__decode_row_16_masks_clip(rowp, info.width, x0, x1,
                                            info.masks[0], info.masks[1], info.masks[2], info.masks[3],
                                            fmt, out);
        } else {
            tlbmp__decode_row_32_masks_clip(rowp, info.width, x0, x1,
                                            info.masks[0], info.masks[1], info.masks[2], info.masks[3],
                                            fmt, out);
        }

        if (writer(user, y, out, span) != 0) {
            rc = TLBMP_RC_ERR;
            goto end;
        }

        y++;
next_row:
        (void)0;
    }

    rc = TLBMP_RC_OK;

end:
    return rc;
}

int tlbmp_decode_stream(const void *bmp, tlbmp_usize size,
                        tlbmp_pixel_format fmt,
                        tlbmp_span_writer writer, void *user,
                        void *scratch, tlbmp_usize scratch_bytes);


int tlbmp_decode_stream_clip(const void *bmp, tlbmp_usize size,
                             tlbmp_pixel_format fmt,
                             int x0, int x1,
                             int y0, int y1,
                             tlbmp_span_writer writer, void *user,
                             void *scratch, tlbmp_usize scratch_bytes);


typedef struct tlbmp_fb {
    void *base;
    int stride;
    tlbmp_pixel_format fmt;
} tlbmp_fb;

int tlbmp_writer_framebuffer(void *user, int y, const void *pixels, int count);

#ifdef __cplusplus
} 
#endif


#ifdef TURBOLIBBMP_EMBEDDED_IMPLEMENTATION


static void *tlbmp__memcpy(void *dst, const void *src, tlbmp_usize n)
{
    
    tlbmp_u8 *d;
    const tlbmp_u8 *s;
    tlbmp_usize i;

    d = (tlbmp_u8 *)dst;
    s = (const tlbmp_u8 *)src;
    i = 0;

    while (i < n) {
        d[i] = s[i];
        i++;
    }
    return dst;
}

static void *tlbmp__memset(void *dst, int v, tlbmp_usize n)
{
    
    tlbmp_u8 *d;
    tlbmp_usize i;

    d = (tlbmp_u8 *)dst;
    i = 0;

    while (i < n) {
        d[i] = (tlbmp_u8)v;
        i++;
    }
    return dst;
}


static int tlbmp__range_ok(tlbmp_usize size, tlbmp_u32 off, tlbmp_u32 need)
{
    
    tlbmp_u32 end;

    end = off + need;
    if (end < off) {
        return 0;
    }
    if ((tlbmp_usize)end > size) {
        return 0;
    }
    return 1;
}

static tlbmp_u16 tlbmp__le16(const tlbmp_u8 *p)
{
    return (tlbmp_u16)((tlbmp_u16)p[0] | ((tlbmp_u16)p[1] << 8));
}

static tlbmp_u32 tlbmp__le32(const tlbmp_u8 *p)
{
    return (tlbmp_u32)((tlbmp_u32)p[0] |
                       ((tlbmp_u32)p[1] << 8) |
                       ((tlbmp_u32)p[2] << 16) |
                       ((tlbmp_u32)p[3] << 24));
}

static int tlbmp__abs_i32(int v)
{
    int r;

    r = v;
    if (r < 0) {
        r = -r;
    }
    return r;
}


static int tlbmp__mask_shift(tlbmp_u32 m)
{
    
    int s;

    s = 0;
    while ((m != 0u) && ((m & 1u) == 0u)) {
        m >>= 1;
        s++;
    }
    return s;
}

static int tlbmp__mask_bits(tlbmp_u32 m)
{
    
    int b;

    b = 0;
    while (m != 0u) {
        if ((m & 1u) != 0u) {
            b++;
        }
        m >>= 1;
    }
    return b;
}

static tlbmp_u8 tlbmp__scale_to_8(tlbmp_u32 v, int bits)
{
    
    tlbmp_u32 r;

    r = v;
    if (bits <= 0) {
        return 0;
    }
    if (bits >= 8) {
        return (tlbmp_u8)(r & 0xFFu);
    }

    
    r = (r << (8 - bits)) | (r >> (2 * bits - 8));
    return (tlbmp_u8)(r & 0xFFu);
}

static void tlbmp__write_px(tlbmp_u8 *dst, tlbmp_pixel_format fmt,
                           tlbmp_u8 r, tlbmp_u8 g, tlbmp_u8 b, tlbmp_u8 a)
{
    
    if (fmt == TLBMP_FMT_RGB565) {
        tlbmp_u16 p;

        p = (tlbmp_u16)(((tlbmp_u16)(r >> 3) << 11) |
                        ((tlbmp_u16)(g >> 2) << 5) |
                        ((tlbmp_u16)(b >> 3) << 0));
        dst[0] = (tlbmp_u8)(p & 0xFFu);
        dst[1] = (tlbmp_u8)((p >> 8) & 0xFFu);
    } else if (fmt == TLBMP_FMT_RGB24) {
        dst[0] = r;
        dst[1] = g;
        dst[2] = b;
    } else if (fmt == TLBMP_FMT_BGR24) {
        dst[0] = b;
        dst[1] = g;
        dst[2] = r;
    } else if (fmt == TLBMP_FMT_RGBA32) {
        dst[0] = r;
        dst[1] = g;
        dst[2] = b;
        dst[3] = a;
    } else {
        
        dst[0] = b;
        dst[1] = g;
        dst[2] = r;
        dst[3] = a;
    }
}


int tlbmp_out_bpp(tlbmp_pixel_format fmt)
{
    int n;

    n = 0;
    if (fmt == TLBMP_FMT_RGB565) {
        n = 2;
    } else if (fmt == TLBMP_FMT_RGB24) {
        n = 3;
    } else if (fmt == TLBMP_FMT_BGR24) {
        n = 3;
    } else if (fmt == TLBMP_FMT_RGBA32) {
        n = 4;
    } else if (fmt == TLBMP_FMT_BGRA32) {
        n = 4;
    }
    return n;
}


int tlbmp_get_info(const void *bmp, tlbmp_usize size, tlbmp_info *out_info)
{
    
    const tlbmp_u8 *p;
    tlbmp_info info;
    int rc;
    tlbmp_u32 off;
    tlbmp_u32 dib_size;
    int w;
    int h;
    int planes;
    int bpp;
    tlbmp_u32 compression;
    tlbmp_u32 clr_used;
    tlbmp_u32 row_bits;
    tlbmp_u32 row_stride;
    tlbmp_u32 masks_off;

    rc = TLBMP_RC_ERR;
    p = (const tlbmp_u8 *)bmp;

    
    if ((bmp == 0) || (out_info == 0)) {
        rc = TLBMP_RC_BAD_ARGS;
        goto end;
    }

    
    if (!tlbmp__range_ok(size, 0u, 14u)) {
        rc = TLBMP_RC_TRUNC;
        goto end;
    }
    if ((p[0] != (tlbmp_u8)('B')) || (p[1] != (tlbmp_u8)('M'))) {
        rc = TLBMP_RC_BAD_FORMAT;
        goto end;
    }

    
    off = tlbmp__le32(p + 10);

    
    if (!tlbmp__range_ok(size, 14u, 4u)) {
        rc = TLBMP_RC_TRUNC;
        goto end;
    }
    dib_size = tlbmp__le32(p + 14);

    
    if (dib_size < 40u) {
        rc = TLBMP_RC_UNSUPPORTED;
        goto end;
    }
    if (!tlbmp__range_ok(size, 14u, dib_size)) {
        rc = TLBMP_RC_TRUNC;
        goto end;
    }

    
    w = (int)tlbmp__le32(p + 18);
    h = (int)tlbmp__le32(p + 22);
    planes = (int)tlbmp__le16(p + 26);
    bpp = (int)tlbmp__le16(p + 28);
    compression = tlbmp__le32(p + 30);
    clr_used = tlbmp__le32(p + 46);

    
    if ((w == 0) || (h == 0) || (planes != 1)) {
        rc = TLBMP_RC_BAD_FORMAT;
        goto end;
    }
    if ((bpp != 1) && (bpp != 4) && (bpp != 8) && (bpp != 16) &&
        (bpp != 24) && (bpp != 32)) {
        rc = TLBMP_RC_UNSUPPORTED;
        goto end;
    }

    
    if ((compression != (tlbmp_u32)TLBMP_BI_RGB) &&
        (compression != (tlbmp_u32)TLBMP_BI_BITFIELDS) &&
        (compression != (tlbmp_u32)TLBMP_BI_ALPHABITFIELDS)) {
        
        rc = TLBMP_RC_UNSUPPORTED;
        goto end;
    }

    
    row_bits = (tlbmp_u32)tlbmp__abs_i32(w) * (tlbmp_u32)bpp;
    row_stride = (row_bits + 31u) / 32u;
    row_stride = row_stride * 4u;

    
    TLBMP_MEMSET(&info, 0, (tlbmp_usize)sizeof(info));
    info.width = w;
    info.height = tlbmp__abs_i32(h);
    info.top_down = (h < 0) ? 1 : 0;
    info.bpp = bpp;
    info.compression = (int)compression;
    info.data_offset = off;
    info.row_stride_src = row_stride;

    
    info.palette_entries = 0u;
    info.palette_offset = 0u;
    if (bpp <= 8) {
        if (clr_used != 0u) {
            info.palette_entries = clr_used;
        } else {
            info.palette_entries = (tlbmp_u32)(1u << (tlbmp_u32)bpp);
        }
        info.palette_offset = 14u + dib_size;

        
        if (!tlbmp__range_ok(size, info.palette_offset, info.palette_entries * 4u)) {
            rc = TLBMP_RC_TRUNC;
            goto end;
        }
    }

    
    info.masks[0] = 0u;
    info.masks[1] = 0u;
    info.masks[2] = 0u;
    info.masks[3] = 0u;

    masks_off = 0u;

    
    if ((compression == (tlbmp_u32)TLBMP_BI_BITFIELDS) ||
        (compression == (tlbmp_u32)TLBMP_BI_ALPHABITFIELDS)) {
        masks_off = 14u + dib_size;
        if (bpp <= 8) {
            masks_off = info.palette_offset + info.palette_entries * 4u;
        }
        if (!tlbmp__range_ok(size, masks_off, 12u)) {
            rc = TLBMP_RC_TRUNC;
            goto end;
        }
        info.masks[0] = tlbmp__le32(p + masks_off + 0u);
        info.masks[1] = tlbmp__le32(p + masks_off + 4u);
        info.masks[2] = tlbmp__le32(p + masks_off + 8u);
        if (compression == (tlbmp_u32)TLBMP_BI_ALPHABITFIELDS) {
            if (!tlbmp__range_ok(size, masks_off, 16u)) {
                rc = TLBMP_RC_TRUNC;
                goto end;
            }
            info.masks[3] = tlbmp__le32(p + masks_off + 12u);
        }
    } else {
        
        if (bpp == 16) {
            
            info.masks[0] = 0x7C00u;
            info.masks[1] = 0x03E0u;
            info.masks[2] = 0x001Fu;
            info.masks[3] = 0x0000u;
        } else if (bpp == 32) {
            info.masks[0] = 0x00FF0000u;
            info.masks[1] = 0x0000FF00u;
            info.masks[2] = 0x000000FFu;
            info.masks[3] = 0xFF000000u;
        }
    }

    
    if (!tlbmp__range_ok(size, info.data_offset, 1u)) {
        rc = TLBMP_RC_TRUNC;
        goto end;
    }

    
    if (!tlbmp__range_ok(size, info.data_offset,
                         info.row_stride_src * (tlbmp_u32)info.height)) {
        rc = TLBMP_RC_TRUNC;
        goto end;
    }

    
    *out_info = info;
    rc = TLBMP_RC_OK;

end:
    return rc;
}


int tlbmp_writer_framebuffer(void *user, int y, const void *pixels, int count)
{
    
    tlbmp_fb *fb;
    tlbmp_u8 *dst;
    const tlbmp_u8 *src;
    int bpp;
    tlbmp_usize n;
    int rc;

    rc = 0;
    fb = (tlbmp_fb *)user;

    if ((fb == 0) || (fb->base == 0)) {
        rc = -1;
        goto end;
    }

    bpp = tlbmp_out_bpp(fb->fmt);
    if (bpp == 0) {
        rc = -1;
        goto end;
    }

    dst = (tlbmp_u8 *)fb->base + (tlbmp_usize)y * (tlbmp_usize)fb->stride;
    src = (const tlbmp_u8 *)pixels;
    n = (tlbmp_usize)count * (tlbmp_usize)bpp;
    TLBMP_MEMCPY(dst, src, n);

end:
    return rc;
}


static void tlbmp__pal_get(const tlbmp_u8 *bmp, tlbmp_u32 pal_off, tlbmp_u32 idx,
                           tlbmp_u8 *r, tlbmp_u8 *g, tlbmp_u8 *b)
{
    
    const tlbmp_u8 *q;

    q = bmp + pal_off + idx * 4u;
    *b = q[0];
    *g = q[1];
    *r = q[2];
}

static void tlbmp__decode_row_paletted(const tlbmp_u8 *src, int width, int bpp,
                                      const tlbmp_u8 *bmp, tlbmp_u32 pal_off, tlbmp_u32 pal_n,
                                      tlbmp_pixel_format fmt, tlbmp_u8 *dst)
{
    
    int x;
    int outbpp;
    tlbmp_u8 r;
    tlbmp_u8 g;
    tlbmp_u8 b;
    tlbmp_u8 a;
    tlbmp_u32 idx;
    tlbmp_u8 byte;
    int shift;

    outbpp = tlbmp_out_bpp(fmt);
    x = 0;
    a = 0xFFu;

    if (bpp == 8) {
        while (x < width) {
            idx = (tlbmp_u32)src[x];
            if (idx >= pal_n) {
                idx = 0u;
            }
            tlbmp__pal_get(bmp, pal_off, idx, &r, &g, &b);
            tlbmp__write_px(dst + (tlbmp_usize)x * (tlbmp_usize)outbpp, fmt, r, g, b, a);
            x++;
        }
    } else if (bpp == 4) {
        while (x < width) {
            byte = src[x >> 1];
            if ((x & 1) == 0) {
                idx = (tlbmp_u32)(byte >> 4);
            } else {
                idx = (tlbmp_u32)(byte & 0x0Fu);
            }
            if (idx >= pal_n) {
                idx = 0u;
            }
            tlbmp__pal_get(bmp, pal_off, idx, &r, &g, &b);
            tlbmp__write_px(dst + (tlbmp_usize)x * (tlbmp_usize)outbpp, fmt, r, g, b, a);
            x++;
        }
    } else {
        
        while (x < width) {
            byte = src[x >> 3];
            shift = 7 - (x & 7);
            idx = (tlbmp_u32)((byte >> shift) & 1u);
            if (idx >= pal_n) {
                idx = 0u;
            }
            tlbmp__pal_get(bmp, pal_off, idx, &r, &g, &b);
            tlbmp__write_px(dst + (tlbmp_usize)x * (tlbmp_usize)outbpp, fmt, r, g, b, a);
            x++;
        }
    }
}

static void tlbmp__decode_row_24(const tlbmp_u8 *src, int width,
                                tlbmp_pixel_format fmt, tlbmp_u8 *dst)
{
    
    int x;
    int outbpp;
    tlbmp_u8 r;
    tlbmp_u8 g;
    tlbmp_u8 b;
    tlbmp_u8 a;

    outbpp = tlbmp_out_bpp(fmt);
    x = 0;
    a = 0xFFu;

    while (x < width) {
        b = src[(tlbmp_usize)x * 3u + 0u];
        g = src[(tlbmp_usize)x * 3u + 1u];
        r = src[(tlbmp_usize)x * 3u + 2u];
        tlbmp__write_px(dst + (tlbmp_usize)x * (tlbmp_usize)outbpp, fmt, r, g, b, a);
        x++;
    }
}

static void tlbmp__decode_row_32_bgra(const tlbmp_u8 *src, int width,
                                     tlbmp_pixel_format fmt, tlbmp_u8 *dst)
{
    
    int x;
    int outbpp;
    tlbmp_u8 r;
    tlbmp_u8 g;
    tlbmp_u8 b;
    tlbmp_u8 a;

    outbpp = tlbmp_out_bpp(fmt);
    x = 0;

    while (x < width) {
        b = src[(tlbmp_usize)x * 4u + 0u];
        g = src[(tlbmp_usize)x * 4u + 1u];
        r = src[(tlbmp_usize)x * 4u + 2u];
        a = src[(tlbmp_usize)x * 4u + 3u];
        tlbmp__write_px(dst + (tlbmp_usize)x * (tlbmp_usize)outbpp, fmt, r, g, b, a);
        x++;
    }
}

static void tlbmp__decode_row_16_masks(const tlbmp_u8 *src, int width,
                                      tlbmp_u32 mr, tlbmp_u32 mg, tlbmp_u32 mb, tlbmp_u32 ma,
                                      tlbmp_pixel_format fmt, tlbmp_u8 *dst)
{
    
    int x;
    int outbpp;
    int sr;
    int sg;
    int sb;
    int sa;
    int br;
    int bg;
    int bb;
    int ba;
    tlbmp_u16 v;
    tlbmp_u32 r;
    tlbmp_u32 g;
    tlbmp_u32 b;
    tlbmp_u32 a;

    outbpp = tlbmp_out_bpp(fmt);
    sr = tlbmp__mask_shift(mr);
    sg = tlbmp__mask_shift(mg);
    sb = tlbmp__mask_shift(mb);
    sa = tlbmp__mask_shift(ma);

    br = tlbmp__mask_bits(mr);
    bg = tlbmp__mask_bits(mg);
    bb = tlbmp__mask_bits(mb);
    ba = tlbmp__mask_bits(ma);

    x = 0;
    while (x < width) {
        v = tlbmp__le16(src + (tlbmp_usize)x * 2u);

        r = ((tlbmp_u32)v & mr) >> (tlbmp_u32)sr;
        g = ((tlbmp_u32)v & mg) >> (tlbmp_u32)sg;
        b = ((tlbmp_u32)v & mb) >> (tlbmp_u32)sb;
        a = 0xFFu;

        if (ma != 0u) {
            a = ((tlbmp_u32)v & ma) >> (tlbmp_u32)sa;
            a = (tlbmp_u32)tlbmp__scale_to_8(a, ba);
        }

        tlbmp__write_px(dst + (tlbmp_usize)x * (tlbmp_usize)outbpp, fmt,
                        tlbmp__scale_to_8(r, br),
                        tlbmp__scale_to_8(g, bg),
                        tlbmp__scale_to_8(b, bb),
                        (tlbmp_u8)a);
        x++;
    }
}

static void tlbmp__decode_row_32_masks(const tlbmp_u8 *src, int width,
                                      tlbmp_u32 mr, tlbmp_u32 mg, tlbmp_u32 mb, tlbmp_u32 ma,
                                      tlbmp_pixel_format fmt, tlbmp_u8 *dst)
{
    
    int x;
    int outbpp;
    int sr;
    int sg;
    int sb;
    int sa;
    int br;
    int bg;
    int bb;
    int ba;
    tlbmp_u32 v;
    tlbmp_u32 r;
    tlbmp_u32 g;
    tlbmp_u32 b;
    tlbmp_u32 a;

    outbpp = tlbmp_out_bpp(fmt);
    sr = tlbmp__mask_shift(mr);
    sg = tlbmp__mask_shift(mg);
    sb = tlbmp__mask_shift(mb);
    sa = tlbmp__mask_shift(ma);

    br = tlbmp__mask_bits(mr);
    bg = tlbmp__mask_bits(mg);
    bb = tlbmp__mask_bits(mb);
    ba = tlbmp__mask_bits(ma);

    x = 0;
    while (x < width) {
        v = tlbmp__le32(src + (tlbmp_usize)x * 4u);

        r = (v & mr) >> (tlbmp_u32)sr;
        g = (v & mg) >> (tlbmp_u32)sg;
        b = (v & mb) >> (tlbmp_u32)sb;

        a = 0xFFu;
        if (ma != 0u) {
            a = (v & ma) >> (tlbmp_u32)sa;
            a = (tlbmp_u32)tlbmp__scale_to_8(a, ba);
        }

        tlbmp__write_px(dst + (tlbmp_usize)x * (tlbmp_usize)outbpp, fmt,
                        tlbmp__scale_to_8(r, br),
                        tlbmp__scale_to_8(g, bg),
                        tlbmp__scale_to_8(b, bb),
                        (tlbmp_u8)a);
        x++;
    }
}



int tlbmp_decode_stream(const void *bmp, tlbmp_usize size,
                        tlbmp_pixel_format fmt,
                        tlbmp_span_writer writer, void *user,
                        void *scratch, tlbmp_usize scratch_bytes)
{
    tlbmp_info info;
    int rc;

    rc = tlbmp_get_info(bmp, size, &info);
    if (rc != TLBMP_RC_OK) {
        goto end;
    }

    rc = tlbmp_decode_stream_clip(bmp, size, fmt,
                                  0, info.width,
                                  0, info.height,
                                  writer, user,
                                  scratch, scratch_bytes);

end:
    return rc;
}

#endif 

#endif 
