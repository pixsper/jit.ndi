//
// This file is part of jit.ndi https://github.com/pixsper/jit.ndi
// Copyright (c) 2024 Pixsper Ltd.
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU Lesser General Public License as
// published by the Free Software Foundation, version 3.
//
// This program is distributed in the hope that it will be useful, but
// WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
// General Public License for more details.
//
// You should have received a copy of the GNU Lesser General Public
// License along with this program.
// If not, see <http://www.gnu.org/licenses/>.

#pragma once

// Asynchronous readback of OpenGL textures into CPU memory using a ring of pixel buffer objects,
// optionally converting to UYVY on the GPU first.
// Kept free of Max and Jitter headers so that the platform OpenGL headers don't clash with them.

typedef struct _jit_ndi_texture_reader jit_ndi_texture_reader;

typedef enum _TextureReadResult
{
	TEXTUREREAD_ERROR = -1,
	TEXTUREREAD_PENDING = 0,
	TEXTUREREAD_READY = 1
} TextureReadResult;

typedef enum _TextureReadFormat
{
	// Bytes in B, G, R, A order, matching NDIlib_FourCC_type_BGRA. Rows are width * 4 bytes.
	TEXTUREREAD_FORMAT_BGRA,
	// Bytes in the same order as a 4-plane char Jitter matrix read back from the texture.
	// Rows are width * 4 bytes.
	TEXTUREREAD_FORMAT_JITTER_PLANES,
	// RGB converted to UYVY on the GPU, matching NDIlib_FourCC_type_UYVY. Alpha is discarded.
	// Rows are width * 2 bytes and width must be even.
	TEXTUREREAD_FORMAT_UYVY
} TextureReadFormat;

typedef enum _TextureReadColorimetry
{
	TEXTUREREAD_COLORIMETRY_BT601,
	TEXTUREREAD_COLORIMETRY_BT709,
	TEXTUREREAD_COLORIMETRY_BT2020
} TextureReadColorimetry;

jit_ndi_texture_reader* jit_ndi_texture_reader_new(void);

// Deletes the reader's OpenGL objects if their context is current, otherwise they are released
// along with the context.
void jit_ndi_texture_reader_free(jit_ndi_texture_reader* reader);

// Whether an OpenGL context is current on this thread.
int jit_ndi_texture_reader_has_context(void);

// Starts reading the texture into a pixel buffer and copies the oldest completed readback into dst,
// so output lags input by two frames. Returns TEXTUREREAD_PENDING until the first readback is ready.
// Requires a current OpenGL context that can see the texture. When flip is set, rows are copied in
// reverse to convert OpenGL's bottom-up order to the top-down order NDI expects. Colorimetry is only
// used for TEXTUREREAD_FORMAT_UYVY.
TextureReadResult jit_ndi_texture_reader_read(jit_ndi_texture_reader* reader,
	unsigned int glid, int rectangle, long width, long height, TextureReadFormat format,
	TextureReadColorimetry colorimetry, void* dst, long dstStride, int flip);

// Describes the last TEXTUREREAD_ERROR, such as a shader compile log.
const char* jit_ndi_texture_reader_get_error(jit_ndi_texture_reader* reader);
