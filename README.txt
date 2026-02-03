TURBOLIBBMP README


WHAT IS THIS
	TurboLibBMP is a small, fast, no-heap BMP decoder and encoder written in C.
	It is designed as a single header library in stb style.
	The library focuses on predictable behavior and full user control.

	Main rules
		you provide all buffers
		the library never allocates memory
		the library never opens files
		the library only works on memory buffers


FOR WHO
	This library is intended for

		C and C++ developers who need simple BMP loading
		Game and engine developers who want full control
		Embedded and MCU developers who cannot use malloc
		Tool and utility authors

	*IMPORTANT*
		If you do not control your buffers
		you should not use this library


PROJECT FILES
	turbolibbmp.h
		General purpose decoder and encoder
		Supports most common BMP variants

	turbolibbmp_embedded.h
		Streaming decoder for embedded systems
		Uses row callbacks
		No stdio, no heap, no libc required


BUILD AND INTEGRATION
	GENERAL VERSION

		In exactly one C or C++ file

			#define TURBOLIBBMP_IMPLEMENTATION
			#include "turbolibbmp.h"

		In all other files

			#include "turbolibbmp.h"


	EMBEDDED VERSION

		In exactly one C or C++ file

			#define TURBOLIBBMP_EMBEDDED_IMPLEMENTATION
			#include "turbolibbmp_embedded.h"

		In all other files

			#include "turbolibbmp_embedded.h"


COMMON TYPES AND CONCEPTS
	RETURN CODES

		tlbmp_rc values

			TLBMP_RC_OK
				Operation completed successfully

			TLBMP_RC_ERR
				Generic internal error

			TLBMP_RC_TRUNC
				Input BMP data is incomplete

			TLBMP_RC_UNSUPPORTED
				Compression or format not supported

			TLBMP_RC_BAD_FORMAT
				Invalid or corrupted BMP header

			TLBMP_RC_BAD_ARGS
				Invalid arguments or insufficient buffers


	PIXEL FORMATS

		tlbmp_pixel_format values

			TLBMP_FMT_RGB565
				16 bit RGB 5:6:5 little endian

			TLBMP_FMT_RGB24
				24 bit R G B

			TLBMP_FMT_BGR24
				24 bit B G R

			TLBMP_FMT_RGBA32
				32 bit R G B A

			TLBMP_FMT_BGRA32
				32 bit B G R A


GENERAL API TURBOLIBBMP.H


TLBMP_INFO STRUCTURE
	Filled by tlbmp_get_info

	Fields

		width
			Image width in pixels

		height
			Image height in pixels
			Negative value means top down layout

		bpp
			Source bits per pixel in the BMP file

		compression
			BMP compression field from DIB header

		data_offset
			File offset to pixel data

		palette_offset
			File offset to color palette

		palette_entries
			Number of palette entries

		top_down
			1 if image rows are stored top to bottom

		row_stride_src
			Source bytes per row including padding

		masks[4]
			Color channel bit masks for bitfields


FUNCTION tlbmp_out_bpp

	int tlbmp_out_bpp(tlbmp_pixel_format fmt);

	Description
		Returns number of bytes per pixel for output format

	Arguments
		fmt
			One of tlbmp_pixel_format values

	Returns
		Bytes per pixel
		0 if format is invalid


FUNCTION tlbmp_get_info

	int tlbmp_get_info(const void *bmp,
			  size_t bmp_size,
			  tlbmp_info *out_info);

	Description
		Parses BMP headers only
		Does not decode pixel data

	Arguments
		bmp
			Pointer to BMP file in memory

		bmp_size
			Size of bmp in bytes

		out_info
			Output structure

	Returns
		TLBMP_RC_OK
		TLBMP_RC_TRUNC
		TLBMP_RC_BAD_FORMAT
		TLBMP_RC_UNSUPPORTED


FUNCTION tlbmp_decode

	int tlbmp_decode(const void *bmp,
			 size_t bmp_size,
			 void *out_pixels,
			 size_t out_size,
			 int out_stride,
			 int out_fmt);

	Description
		Decodes full BMP into user buffer

	Arguments
		bmp
			Pointer to BMP data

		bmp_size
			Size of BMP data

		out_pixels
			Destination buffer

		out_size
			Size of destination buffer

		out_stride
			Bytes per output row
			Set 0 for tight packing

		out_fmt
			Output pixel format

	Returns
		TLBMP_RC_OK
		TLBMP_RC_BAD_ARGS
		TLBMP_RC_TRUNC
		TLBMP_RC_BAD_FORMAT
		TLBMP_RC_UNSUPPORTED


FUNCTION tlbmp_encode_bmp24_size

	size_t tlbmp_encode_bmp24_size(int width, int height);

	Description
		Returns required buffer size for 24bpp BMP

	Returns
		Required bytes


FUNCTION tlbmp_encode_bmp24

	int tlbmp_encode_bmp24(const void *pixels,
			       int width,
			       int height,
			       int in_stride,
			       int in_fmt,
			       void *out_bmp,
			       size_t out_size,
			       size_t *out_written);

	Description
		Encodes raw pixels into 24bpp BMP

	Returns
		TLBMP_RC_OK
		TLBMP_RC_BAD_ARGS
		TLBMP_RC_ERR


FUNCTION tlbmp_encode_bmp32_size

	size_t tlbmp_encode_bmp32_size(int width, int height);


FUNCTION tlbmp_encode_bmp32

	Same behavior as tlbmp_encode_bmp24 but outputs 32bpp BMP


EMBEDDED API TURBOLIBBMP_EMBEDDED.H


CALLBACK tlbmp_span_writer

	int writer(void *user,
		   int y,
		   const void *pixels,
		   int count);

	Description
		Called once per decoded row

	Arguments
		user
			User context pointer

		y
			Row index

		pixels
			Row buffer

		count
			Pixels in row


FUNCTION tlbmp_decode_stream

	int tlbmp_decode_stream(const void *bmp,
			         tlbmp_usize size,
			         tlbmp_pixel_format fmt,
			         tlbmp_span_writer writer,
			         void *user,
			         void *scratch,
			         tlbmp_usize scratch_bytes);

	Description
		Decodes BMP row by row

	Arguments
		scratch
			Temporary row buffer

		scratch_bytes
			Must be width * tlbmp_out_bpp(fmt)

	Returns
		TLBMP_RC_OK
		TLBMP_RC_TRUNC
		TLBMP_RC_BAD_FORMAT
		TLBMP_RC_BAD_ARGS
		TLBMP_RC_UNSUPPORTED


FUNCTION tlbmp_writer_framebuffer

	int tlbmp_writer_framebuffer(void *user,
				 int y,
				 const void *pixels,
				 int count);

	Description
		Copies rows directly into framebuffer


USAGE EXAMPLES


DESKTOP DECODE EXAMPLE

	#define TURBOLIBBMP_IMPLEMENTATION
	#include "turbolibbmp.h"

	static unsigned char framebuffer[640 * 480 * 4];

	int load_image(const void *bmp, size_t size)
	{
		int rc;

		rc = tlbmp_decode(bmp, size,
				 framebuffer,
				 sizeof(framebuffer),
				 640 * 4,
				 TLBMP_FMT_RGBA32);

		return rc;
	}


DESKTOP ENCODE EXAMPLE

	#define TURBOLIBBMP_IMPLEMENTATION
	#include "turbolibbmp.h"

	static unsigned char rgb[256 * 256 * 3];
	static unsigned char outbmp[128 * 1024];

	int save_image(void)
	{
		int rc;
		size_t need;
		size_t written;

		need = tlbmp_encode_bmp24_size(256, 256);

		if (need > sizeof(outbmp)) {
			return TLBMP_RC_BAD_ARGS;
		}

		rc = tlbmp_encode_bmp24(rgb,
				 256, 256,
				 0,
				 TLBMP_IN_RGB24,
				 outbmp,
				 sizeof(outbmp),
				 &written);

		return rc;
	}


EMBEDDED LCD EXAMPLE

	#define TURBOLIBBMP_EMBEDDED_IMPLEMENTATION
	#include "turbolibbmp_embedded.h"

	static int lcd_writer(void *user, int y, const void *pixels, int count)
	{
		(void)user;

		// configure lcd window
		// send pixels to display

		return 0;
	}

	static tlbmp_u8 rowbuf[320 * 2];

	int draw_to_lcd(const void *bmp, tlbmp_usize size)
	{
		int rc;

		rc = tlbmp_decode_stream(bmp,
				 size,
				 TLBMP_FMT_RGB565,
				 lcd_writer,
				 0,
				 rowbuf,
				 sizeof(rowbuf));

		return rc;
	}


SUPPORT

	Ko-fi
		https://ko-fi.com/ferki
		This path of support *temporarily not working*

	BTC
		bc1qd6rnejket3slkwr3nvz22fcdejmlygzmswpqaa


LICENSE
	GPL-3.0
