TURBOLIBBMP README


WHAT IS THIS
	TurboLibBMP is a small, fast BMP decoder and encoder written in C.
	It is designed as a single header library in stb style.
	The library focuses on predictable behavior and full user control.

	Main rules
		you provide all buffers
		the library never allocates memory
		the library never opens files
		the library only works on memory buffers
		the library does not require file system access
		the library does not spawn threads
		the library is reentrant and deterministic

	Design philosophy
		No surprises
		No hidden memory usage
		No hidden I O
		No global state that changes behavior

	*IMPORTANT*
		If your environment cannot guarantee stable buffers
		this library is not a good fit


FOR WHO
	This library is intended for

		C and C++ developers who need simple BMP loading and saving
		Game and engine developers who want full control over memory and formats
		Embedded and MCU developers who cannot use dynamic allocations
		Tool and utility authors who operate on memory blobs
		System programmers who care about predictable runtime

	Typical use cases
		Decode a BMP loaded by your own loader into RGBA32 or RGB565
		Encode a screenshot buffer into a BMP for debugging or tooling
		Stream decode a BMP directly into LCD DMA without a full framebuffer
		Partial redraw on LCD by decoding only a rectangle

	*IMPORTANT*
		If you do not control your buffers
		you should not use this library


PROJECT FILES
	turbolibbmp.h
		General purpose decoder and encoder
		Works on complete BMP file already in memory
		Decodes into a caller provided output buffer
		Encodes uncompressed 24bpp and 32bpp BMP
		Uses standard integer headers only

	turbolibbmp_embedded.h
		Streaming decoder for embedded systems
		Works on complete BMP file already in memory
		Output is produced row by row via callback
		Optional clip rectangle decode for partial updates
		No stdio, no heap, optional no libc


DESIGN GOALS
	Core goals
		No allocations
		No stdio
		Predictable runtime
		Small binary
		Simple C API with extern C for C++

	ESS goals
		Energy efficient
			Do less work when possible
			Avoid unnecessary conversions
			Avoid unnecessary memory writes
			Allow partial decode for partial redraw

		Speed
			Fast paths for common formats
			Tight loops with low branching
			Minimal parsing overhead

		Small binary
			No big dependency chains
			Simple helpers instead of heavy abstractions
			No debug printing in library

	Supported input model
		Input must be a complete BMP file already in memory
		BMP is not streamed from disk
		BMP is not read from stdio
		BMP is not pulled by callbacks

	Output model
		General version
			You provide output pixel buffer and stride
			Decoder writes full image

		Embedded version
			You provide a scratch buffer for one output row or one span
			Decoder calls writer callback per row
			You decide how and where pixels go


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


VERSION INFORMATION
	Current version
		0.1.0

	What changed in this update
		Fast decode paths for common uncompressed BMP
			24bpp BI_RGB
			32bpp BI_RGB
			Reduced per pixel overhead
			Reduced branching in hot loops

		New embedded API for partial decode
			tlbmp_decode_stream_clip
			Decode only a rectangle
			Perfect for partial LCD refresh
			Reduces compute and IO therefore reduces energy usage

	Compatibility notes
		No API breakage for existing functions
		Old code that used tlbmp_decode_stream still works
		New API is additive


COMMON TYPES AND CONCEPTS
	This project ships two headers.
	They have similar naming but are not identical APIs.
	Read the correct section for your header.

	GENERAL HEADER
		turbolibbmp.h

	EMBEDDED HEADER
		turbolibbmp_embedded.h


GENERAL HEADER TYPES AND CODES
	RETURN CODES
		tlbmp_rc values in turbolibbmp.h

			TLBMP_OK
				Operation completed successfully

			TLBMP_BAD_PARAM
				Invalid pointer or invalid argument

			TLBMP_NOT_BMP
				Input buffer is not a BMP file

			TLBMP_TRUNCATED
				Input buffer is too small for declared offsets and sizes

			TLBMP_CORRUPT
				Header or data contains inconsistent values

			TLBMP_UNSUPPORTED
				BMP variant exists but is not supported by this library

			TLBMP_TOO_SMALL
				Output buffer is not large enough for requested operation


	OUTPUT FORMATS
		tlbmp_out_fmt values

			TLBMP_OUT_RGBA32
				4 bytes per pixel
				R G B A layout

			TLBMP_OUT_BGRA32
				4 bytes per pixel
				B G R A layout

			TLBMP_OUT_RGB24
				3 bytes per pixel
				R G B layout

			TLBMP_OUT_BGR24
				3 bytes per pixel
				B G R layout

			TLBMP_OUT_RGB565
				2 bytes per pixel
				RRRRRGGGGGGBBBBB little endian


	INPUT FORMATS FOR ENCODER
		tlbmp_in_fmt values

			TLBMP_IN_RGBA32
			TLBMP_IN_BGRA32
			TLBMP_IN_RGB24
			TLBMP_IN_BGR24
			TLBMP_IN_RGB565

	Notes about RGB565
		Bytes are little endian
		Bit layout is 5:6:5
		This matches typical MCU LCD formats


EMBEDDED HEADER TYPES AND CODES
	RETURN CODES
		tlbmp_rc values in turbolibbmp_embedded.h

			TLBMP_RC_OK
				Operation completed successfully

			TLBMP_RC_ERR
				Generic internal error or writer error

			TLBMP_RC_TRUNC
				Input BMP data is incomplete

			TLBMP_RC_UNSUPPORTED
				Compression or format not supported

			TLBMP_RC_BAD_FORMAT
				Invalid or corrupted BMP header

			TLBMP_RC_BAD_ARGS
				Invalid arguments or insufficient scratch buffer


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


MEMORY AND BUFFER MODEL
	No allocations
		All functions operate only on buffers you provide
		The library never calls malloc or free
		The library never grows buffers internally
		The library never caches images globally

	Input buffer ownership
		You own the BMP memory buffer
		The buffer must remain valid during decode encode calls
		The library does not keep pointers after it returns

	Output buffer ownership
		You own output pixels or output BMP buffer
		The library writes into it and returns
		The library does not keep pointers after it returns

	Embedded scratch buffer
		The scratch buffer is a temporary row or span buffer
		It is required because conversion may be needed
		You allocate it statically or from your own pool
		The library never allocates it


FORMAT SUPPORT
	GENERAL HEADER DECODE SUPPORT
		Uncompressed BI_RGB
			1bpp paletted
			4bpp paletted
			8bpp paletted
			16bpp direct
			24bpp direct
			32bpp direct

		Bitfields
			16bpp BI_BITFIELDS
			32bpp BI_BITFIELDS
			16bpp BI_ALPHABITFIELDS
			32bpp BI_ALPHABITFIELDS

		RLE
			RLE4 for 4bpp
			RLE8 for 8bpp

	GENERAL HEADER ENCODE SUPPORT
		Uncompressed only
			24bpp BMP output
			32bpp BMP output

	EMBEDDED HEADER DECODE SUPPORT
		Designed for common embedded formats
		Supports BI_RGB and bitfields for common cases
		Supports palette formats for 1 4 8 bpp
		Does not decode RLE in embedded header by default

	*IMPORTANT*
		If you need RLE on embedded
		use general header or extend embedded header yourself


FAST PATHS AND ESS NOTES
	What is a fast path
		A fast path is a specialized loop for a common input and output combination.
		It avoids unnecessary conversions and avoids unnecessary helper calls.

	Where fast paths apply
		General header decoder for
			24bpp BI_RGB
			32bpp BI_RGB

	Why this improves ESS
		Energy
			Less instructions executed
			Less branching mispredict
			Less memory traffic in conversion logic

		Speed
			Direct copy when output matches input layout
			Simple channel swap when output needs it
			Fallback to generic decode for uncommon output formats

		Small binary
			The fast path code is small and replaces many helper calls in the hot loop
			It is an additive change with minimal footprint


GENERAL API TURBOLIBBMP.H


TLBMP_INFO STRUCTURE
	Filled by tlbmp_get_info

	Fields

		width
			Image width in pixels
			Must be positive

		height
			Image height in pixels
			Always stored as absolute value in this struct
			Top down layout is represented by top_down flag

		bpp
			Bits per pixel as stored in the BMP

		compression
			Compression field from BMP DIB header
			Common values
				0 BI_RGB
				1 BI_RLE8
				2 BI_RLE4
				3 BI_BITFIELDS
				6 BI_ALPHABITFIELDS

		dib_size
			DIB header size in bytes
			Common values
				12 BITMAPCOREHEADER
				40 BITMAPINFOHEADER
				Other values are accepted when compatible

		data_offset
			File offset to pixel data start
			This is the value stored in the BMP file header

		colors_used
			Color palette entry count from BMP header
			May be 0 meaning default palette size

		top_down
			1 if rows are stored top to bottom
			0 if rows are stored bottom to top

		r_mask g_mask b_mask a_mask
			Bit masks for bitfield formats
			Used when compression indicates bitfields
			May be zero for some files, then defaults may be assumed


FUNCTION tlbmp_get_info

	int tlbmp_get_info(const void *bmp, size_t bmp_size, tlbmp_info *out_info);

	Description
		Parses BMP headers only.
		Does not decode pixel data.
		Fills tlbmp_info with width height bpp compression offsets and masks.

	Arguments
		bmp
			Pointer to BMP file in memory

		bmp_size
			Size of BMP buffer in bytes

		out_info
			Pointer to tlbmp_info that will be filled

	Returns
		TLBMP_OK
		TLBMP_BAD_PARAM
		TLBMP_NOT_BMP
		TLBMP_TRUNCATED
		TLBMP_CORRUPT
		TLBMP_UNSUPPORTED

	Notes
		This function is useful when you want to size your output buffer.
		You can call tlbmp_tight_stride and multiply by height to compute required size.


FUNCTION tlbmp_decode

	int tlbmp_decode(const void *bmp, size_t bmp_size,
			 void *out_pixels, size_t out_size,
			 int out_stride, int out_fmt);

	Description
		Decodes BMP into a caller provided output buffer.

	Arguments
		bmp
			Pointer to BMP bytes in memory

		bmp_size
			Size of BMP buffer in bytes

		out_pixels
			Destination pixel buffer

		out_size
			Size of destination pixel buffer in bytes

		out_stride
			Bytes per output row
			If 0, decoder assumes tight packing

		out_fmt
			One of tlbmp_out_fmt values

	Returns
		TLBMP_OK
		TLBMP_BAD_PARAM
		TLBMP_NOT_BMP
		TLBMP_TRUNCATED
		TLBMP_CORRUPT
		TLBMP_UNSUPPORTED
		TLBMP_TOO_SMALL

	Output buffer sizing
		Recommended steps
			call tlbmp_get_info
			compute stride using tlbmp_tight_stride or your own stride
			required_bytes = stride * height
			check required_bytes <= out_size

	Important behavioral notes
		Rows in output are always in top to bottom order.
		This means even if BMP is stored bottom up, output is normalized.

	Fast path note
		For uncompressed 24 and 32 bpp files, decoder may use fast path.
		This does not change results, only performance.

	*IMPORTANT*
		If you provide an out_stride smaller than tight stride
		decoder returns TLBMP_TOO_SMALL


FUNCTION tlbmp_bytes_per_pixel

	size_t tlbmp_bytes_per_pixel(int fmt);

	Description
		Returns bytes per pixel for tlbmp_out_fmt.

	Arguments
		fmt
			tlbmp_out_fmt value

	Returns
		4 for RGBA32 BGRA32
		3 for RGB24 BGR24
		2 for RGB565
		0 if invalid


FUNCTION tlbmp_tight_stride

	size_t tlbmp_tight_stride(int width, int fmt);

	Description
		Returns tight stride in bytes
		This is width * bytes_per_pixel(fmt)

	Arguments
		width
			Image width

		fmt
			tlbmp_out_fmt

	Returns
		0 on invalid input
		Otherwise tight stride


FUNCTION tlbmp_encode_bmp24_size

	size_t tlbmp_encode_bmp24_size(int width, int height);

	Description
		Returns required output buffer size to encode a 24bpp BMP.

	Arguments
		width
			Width in pixels

		height
			Height in pixels

	Returns
		0 on invalid width height
		Otherwise the size in bytes including headers and row padding

	Notes
		BMP rows are padded to 4 bytes.
		This function includes that padding.


FUNCTION tlbmp_encode_bmp24

	int tlbmp_encode_bmp24(const void *pixels, int width, int height,
			       int in_stride, int in_fmt,
			       void *out_bmp, size_t out_size,
			       size_t *out_written);

	Description
		Encodes caller provided pixels into a 24bpp uncompressed BMP file.

	Arguments
		pixels
			Pointer to input pixels

		width height
			Image dimensions

		in_stride
			Bytes per input row
			If 0, tight stride is assumed

		in_fmt
			One of tlbmp_in_fmt values
			Controls how input pixels are interpreted

		out_bmp
			Output buffer where BMP file will be written

		out_size
			Size of out_bmp buffer in bytes

		out_written
			Optional pointer where written byte count will be stored

	Returns
		TLBMP_OK
		TLBMP_BAD_PARAM
		TLBMP_TOO_SMALL

	Important notes
		The output BMP is stored bottom up.
		The encoder will write rows in BMP standard order.

	Buffer sizing
		Use tlbmp_encode_bmp24_size and compare with out_size.


FUNCTION tlbmp_encode_bmp32_size

	size_t tlbmp_encode_bmp32_size(int width, int height);

	Description
		Returns required output buffer size to encode a 32bpp BMP.

	Notes
		Rows are padded to 4 bytes but 32bpp rows already align naturally.


FUNCTION tlbmp_encode_bmp32

	int tlbmp_encode_bmp32(const void *pixels, int width, int height,
			       int in_stride, int in_fmt,
			       void *out_bmp, size_t out_size,
			       size_t *out_written);

	Description
		Encodes caller pixels into a 32bpp uncompressed BMP.

	Notes
		Input alpha is preserved when in_fmt includes alpha.
		Output BMP is BI_RGB 32bpp with BGRA byte order.


EMBEDDED API TURBOLIBBMP_EMBEDDED.H


OVERVIEW
	The embedded header is designed for systems where
		full frame buffers are too large
		or where you want to push rows directly to LCD DMA
		or where you want partial updates with minimal energy usage

	Important properties
		No heap
		Optional no libc
		No stdio
		Works with bare metal and RTOS
		Output is controlled by writer callback


CALLBACK tlbmp_span_writer

	int writer(void *user, int y, const void *pixels, int count);

	Description
		Called by the decoder to output decoded pixels.

	Arguments
		user
			User context pointer
			You pass it into decode function

		y
			Output row index
			This is the row coordinate in normalized top to bottom order

		pixels
			Pointer to temporary row or span buffer
			Valid only during callback call

		count
			Number of pixels in this row or span
			For full row decode this equals width
			For clip decode this equals x1 - x0

	Return value
		Return 0 for success
		Any nonzero value signals error and stops decoding


FUNCTION tlbmp_out_bpp

	int tlbmp_out_bpp(tlbmp_pixel_format fmt);

	Description
		Returns bytes per pixel for embedded output format

	Returns
		2 3 4 or 0 if invalid


FUNCTION tlbmp_get_info

	int tlbmp_get_info(const void *bmp, tlbmp_usize size, tlbmp_info *out_info);

	Description
		Parses BMP headers for the embedded decoder.
		Fills embedded tlbmp_info.
		This info includes palette offsets and stride.

	Important notes
		This is not the same tlbmp_info as in the general header.
		Do not mix structs between headers.


FUNCTION tlbmp_decode_stream

	int tlbmp_decode_stream(const void *bmp, tlbmp_usize size,
				tlbmp_pixel_format fmt,
				tlbmp_span_writer writer, void *user,
				void *scratch, tlbmp_usize scratch_bytes);

	Description
		Decodes the full BMP image row by row.
		Calls writer once per output row.

	Arguments
		fmt
			Output format of produced pixels

		writer user
			Your callback and your context

		scratch
			Temporary output row buffer

		scratch_bytes
			Must be at least
				width * tlbmp_out_bpp(fmt)

	Returns
		TLBMP_RC_OK
		TLBMP_RC_TRUNC
		TLBMP_RC_BAD_FORMAT
		TLBMP_RC_BAD_ARGS
		TLBMP_RC_UNSUPPORTED

	Energy and speed notes
		This function already avoids full framebuffer usage.
		Energy usage is lower than full decode because memory writes are minimal.


FUNCTION tlbmp_decode_stream_clip

	int tlbmp_decode_stream_clip(const void *bmp, tlbmp_usize size,
				     tlbmp_pixel_format fmt,
				     int x0, int x1,
				     int y0, int y1,
				     tlbmp_span_writer writer, void *user,
				     void *scratch, tlbmp_usize scratch_bytes);

	Description
		Decodes only a selected rectangle of the BMP.
		This is designed for partial LCD refresh and partial redraw logic.

	Rectangle definition
		x0
			left coordinate inclusive

		x1
			right coordinate exclusive

		y0
			top coordinate inclusive

		y1
			bottom coordinate exclusive

	Behavior
		Coordinates are clamped to the valid image range.
		If the rectangle becomes empty, writer may be called with count 0.
		Output row index y passed to writer is the real image y coordinate.
		Output pixels contain only the span x0..x1.

	Scratch sizing
		Must be at least
			(x1 - x0) * tlbmp_out_bpp(fmt)

	Why this matters
		Embedded GUIs often update small rectangles.
		Decoding only what you draw reduces CPU work.
		Reduced CPU work reduces energy.
		Reduced pixel IO reduces energy.
		This is a direct ESS feature.

	Returns
		TLBMP_RC_OK
		TLBMP_RC_TRUNC
		TLBMP_RC_BAD_FORMAT
		TLBMP_RC_BAD_ARGS
		TLBMP_RC_UNSUPPORTED
		TLBMP_RC_ERR


FUNCTION tlbmp_writer_framebuffer

	int tlbmp_writer_framebuffer(void *user, int y, const void *pixels, int count);

	Description
		A provided helper writer that copies decoded rows into a framebuffer.

	How to use
		Fill tlbmp_fb with base stride fmt
		Pass tlbmp_writer_framebuffer as writer
		Pass pointer to tlbmp_fb as user

	Notes
		This is a convenience helper for simple targets.
		It still respects the no allocation rule.


USAGE EXAMPLES
	These examples follow the same core rules
		no allocations
		no file IO in the library
		user controlled buffers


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
				  TLBMP_OUT_RGBA32);

		return rc;
	}


DESKTOP DECODE WITH AUTO STRIDE EXAMPLE
	#define TURBOLIBBMP_IMPLEMENTATION
	#include "turbolibbmp.h"

	static unsigned char framebuffer[800 * 600 * 2];

	int load_rgb565_tight(const void *bmp, size_t size)
	{
		int rc;
		int stride;

		stride = 0;

		rc = tlbmp_decode(bmp, size,
				  framebuffer,
				  sizeof(framebuffer),
				  stride,
				  TLBMP_OUT_RGB565);

		return rc;
	}


DESKTOP GET INFO AND SIZE OUTPUT EXAMPLE
	#define TURBOLIBBMP_IMPLEMENTATION
	#include "turbolibbmp.h"

	static unsigned char outbuf[1024 * 1024 * 4];

	int decode_with_info(const void *bmp, size_t size)
	{
		tlbmp_info info;
		size_t stride;
		size_t need;
		int rc;

		rc = tlbmp_get_info(bmp, size, &info);
		if (rc != TLBMP_OK) {
			return rc;
		}

		stride = tlbmp_tight_stride(info.width, TLBMP_OUT_RGBA32);
		need = stride * (size_t)info.height;

		if (need > sizeof(outbuf)) {
			return TLBMP_TOO_SMALL;
		}

		rc = tlbmp_decode(bmp, size,
				  outbuf,
				  sizeof(outbuf),
				  (int)stride,
				  TLBMP_OUT_RGBA32);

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
			return TLBMP_TOO_SMALL;
		}

		written = 0;

		rc = tlbmp_encode_bmp24(rgb,
					256, 256,
					0,
					TLBMP_IN_RGB24,
					outbmp,
					sizeof(outbmp),
					&written);

		return rc;
	}


DESKTOP ENCODE 32BPP EXAMPLE
	#define TURBOLIBBMP_IMPLEMENTATION
	#include "turbolibbmp.h"

	static unsigned char rgba[128 * 128 * 4];
	static unsigned char outbmp[128 * 1024];

	int save_image32(void)
	{
		int rc;
		size_t need;
		size_t written;

		need = tlbmp_encode_bmp32_size(128, 128);

		if (need > sizeof(outbmp)) {
			return TLBMP_TOO_SMALL;
		}

		written = 0;

		rc = tlbmp_encode_bmp32(rgba,
					128, 128,
					0,
					TLBMP_IN_RGBA32,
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
		// count pixels in selected fmt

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


EMBEDDED PARTIAL LCD EXAMPLE
	#define TURBOLIBBMP_EMBEDDED_IMPLEMENTATION
	#include "turbolibbmp_embedded.h"

	static int lcd_writer(void *user, int y, const void *pixels, int count)
	{
		(void)user;

		// set window for one row of a rectangle
		// push span pixels to lcd dma

		return 0;
	}

	static tlbmp_u8 spanbuf[200 * 2];

	int draw_rect(const void *bmp, tlbmp_usize size)
	{
		int rc;

		// decode rectangle x 50..250 and y 40..120
		rc = tlbmp_decode_stream_clip(
			bmp,
			size,
			TLBMP_FMT_RGB565,
			50, 250,
			40, 120,
			lcd_writer,
			0,
			spanbuf,
			sizeof(spanbuf)
		);

		return rc;
	}


EMBEDDED FRAMEBUFFER WRITER EXAMPLE
	#define TURBOLIBBMP_EMBEDDED_IMPLEMENTATION
	#include "turbolibbmp_embedded.h"

	static tlbmp_u8 fb_mem[320 * 240 * 2];

	int draw_to_fb(const void *bmp, tlbmp_usize size)
	{
		tlbmp_fb fb;
		static tlbmp_u8 rowbuf[320 * 2];

		fb.base = fb_mem;
		fb.stride = 320 * 2;
		fb.fmt = TLBMP_FMT_RGB565;

		return tlbmp_decode_stream(
			bmp,
			size,
			TLBMP_FMT_RGB565,
			tlbmp_writer_framebuffer,
			&fb,
			rowbuf,
			sizeof(rowbuf)
		);
	}


SUPPORT
	Ko-fi
		https://ko-fi.com/ferki
		This path of support *temporarily not working*

	BTC
		bc1qd6rnejket3slkwr3nvz22fcdejmlygzmswpqaa


LICENSE
	GPL-3.0