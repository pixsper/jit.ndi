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

#include "jit.ndi.send.gl.h"

#include <stdlib.h>
#include <string.h>

#if defined(__APPLE__)

#define GL_SILENCE_DEPRECATION
#include <OpenGL/OpenGL.h>
#include <OpenGL/gl.h>
#include <OpenGL/glext.h>

#define CURRENT_GL_CONTEXT() ((void*)CGLGetCurrentContext())

#elif defined(_WIN32)

#include <windows.h>
#include <GL/gl.h>

#define CURRENT_GL_CONTEXT() ((void*)wglGetCurrentContext())

#else
#error "Unsupported platform"
#endif

// Constants missing from older OpenGL headers (notably the OpenGL 1.1 header on Windows)
#ifndef GL_BGRA
#define GL_BGRA 0x80E1
#endif
#ifndef GL_UNSIGNED_INT_8_8_8_8
#define GL_UNSIGNED_INT_8_8_8_8 0x8035
#endif
#ifndef GL_UNSIGNED_INT_8_8_8_8_REV
#define GL_UNSIGNED_INT_8_8_8_8_REV 0x8367
#endif
#ifndef GL_TEXTURE_RECTANGLE
#define GL_TEXTURE_RECTANGLE 0x84F5
#endif
#ifndef GL_TEXTURE_BINDING_RECTANGLE
#define GL_TEXTURE_BINDING_RECTANGLE 0x84F6
#endif
#ifndef GL_PIXEL_PACK_BUFFER
#define GL_PIXEL_PACK_BUFFER 0x88EB
#endif
#ifndef GL_PIXEL_PACK_BUFFER_BINDING
#define GL_PIXEL_PACK_BUFFER_BINDING 0x88ED
#endif
#ifndef GL_STREAM_READ
#define GL_STREAM_READ 0x88E1
#endif
#ifndef GL_READ_ONLY
#define GL_READ_ONLY 0x88B8
#endif

#if defined(_WIN32)

// Buffer object functions are not exported by opengl32.dll and have to be loaded from the driver
typedef ptrdiff_t GLsizeiptr;

typedef void (APIENTRY* PFN_GLGENBUFFERS)(GLsizei n, GLuint* buffers);
typedef void (APIENTRY* PFN_GLDELETEBUFFERS)(GLsizei n, const GLuint* buffers);
typedef void (APIENTRY* PFN_GLBINDBUFFER)(GLenum target, GLuint buffer);
typedef void (APIENTRY* PFN_GLBUFFERDATA)(GLenum target, GLsizeiptr size, const void* data, GLenum usage);
typedef void* (APIENTRY* PFN_GLMAPBUFFER)(GLenum target, GLenum access);
typedef GLboolean (APIENTRY* PFN_GLUNMAPBUFFER)(GLenum target);

static PFN_GLGENBUFFERS pglGenBuffers;
static PFN_GLDELETEBUFFERS pglDeleteBuffers;
static PFN_GLBINDBUFFER pglBindBuffer;
static PFN_GLBUFFERDATA pglBufferData;
static PFN_GLMAPBUFFER pglMapBuffer;
static PFN_GLUNMAPBUFFER pglUnmapBuffer;

#define glGenBuffers pglGenBuffers
#define glDeleteBuffers pglDeleteBuffers
#define glBindBuffer pglBindBuffer
#define glBufferData pglBufferData
#define glMapBuffer pglMapBuffer
#define glUnmapBuffer pglUnmapBuffer

static int load_gl_functions(void)
{
	if (pglUnmapBuffer != NULL)
		return 1;

	pglGenBuffers = (PFN_GLGENBUFFERS)wglGetProcAddress("glGenBuffers");
	pglDeleteBuffers = (PFN_GLDELETEBUFFERS)wglGetProcAddress("glDeleteBuffers");
	pglBindBuffer = (PFN_GLBINDBUFFER)wglGetProcAddress("glBindBuffer");
	pglBufferData = (PFN_GLBUFFERDATA)wglGetProcAddress("glBufferData");
	pglMapBuffer = (PFN_GLMAPBUFFER)wglGetProcAddress("glMapBuffer");
	pglUnmapBuffer = (PFN_GLUNMAPBUFFER)wglGetProcAddress("glUnmapBuffer");

	if (!pglGenBuffers || !pglDeleteBuffers || !pglBindBuffer || !pglBufferData || !pglMapBuffer || !pglUnmapBuffer)
	{
		pglUnmapBuffer = NULL;
		return 0;
	}

	return 1;
}

#else

static int load_gl_functions(void)
{
	return 1;
}

#endif

// Three buffers give the GPU two frames to finish each readback before it is mapped
#define NUM_PBOS 3

struct _jit_ndi_texture_reader
{
	void* context;
	GLuint pbos[NUM_PBOS];
	long width;
	long height;
	TextureReadFormat format;
	int writeIndex;
	int filledCount;
};

jit_ndi_texture_reader* jit_ndi_texture_reader_new(void)
{
	return (jit_ndi_texture_reader*)calloc(1, sizeof(jit_ndi_texture_reader));
}

static void delete_buffers(jit_ndi_texture_reader* reader)
{
	// Buffers can only be deleted from their own context. If another context is current, they are
	// released when their context is destroyed.
	if (reader->pbos[0] != 0 && reader->context == CURRENT_GL_CONTEXT() && load_gl_functions())
		glDeleteBuffers(NUM_PBOS, reader->pbos);

	memset(reader->pbos, 0, sizeof(reader->pbos));
	reader->context = NULL;
	reader->writeIndex = 0;
	reader->filledCount = 0;
}

void jit_ndi_texture_reader_free(jit_ndi_texture_reader* reader)
{
	if (reader == NULL)
		return;

	delete_buffers(reader);
	free(reader);
}

int jit_ndi_texture_reader_has_context(void)
{
	return CURRENT_GL_CONTEXT() != NULL;
}

static void clear_gl_errors(void)
{
	for (int i = 0; i < 16 && glGetError() != GL_NO_ERROR; ++i)
	{
	}
}

TextureReadResult jit_ndi_texture_reader_read(jit_ndi_texture_reader* reader,
	unsigned int glid, int rectangle, long width, long height, TextureReadFormat format,
	void* dst, long dstStride, int flip)
{
	void* context = CURRENT_GL_CONTEXT();

	if (reader == NULL || context == NULL || glid == 0 || width <= 0 || height <= 0 || !load_gl_functions())
		return TEXTUREREAD_ERROR;

	const long rowBytes = width * 4;
	const GLsizeiptr bufferSize = (GLsizeiptr)rowBytes * height;

	if (context != reader->context || width != reader->width || height != reader->height || format != reader->format)
	{
		delete_buffers(reader);

		reader->context = context;
		reader->width = width;
		reader->height = height;
		reader->format = format;

		GLint previousPackBuffer = 0;
		glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING, &previousPackBuffer);

		glGenBuffers(NUM_PBOS, reader->pbos);
		for (int i = 0; i < NUM_PBOS; ++i)
		{
			glBindBuffer(GL_PIXEL_PACK_BUFFER, reader->pbos[i]);
			glBufferData(GL_PIXEL_PACK_BUFFER, bufferSize, NULL, GL_STREAM_READ);
		}

		glBindBuffer(GL_PIXEL_PACK_BUFFER, (GLuint)previousPackBuffer);
	}

	GLint previousPackBuffer = 0, previousPackAlignment = 4, previousPackRowLength = 0;
	glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING, &previousPackBuffer);
	glGetIntegerv(GL_PACK_ALIGNMENT, &previousPackAlignment);
	glGetIntegerv(GL_PACK_ROW_LENGTH, &previousPackRowLength);

	// Jitter textures are usually rectangle textures, but try the other target if binding fails
	GLenum targets[2] = { GL_TEXTURE_RECTANGLE, GL_TEXTURE_2D };
	if (!rectangle)
	{
		targets[0] = GL_TEXTURE_2D;
		targets[1] = GL_TEXTURE_RECTANGLE;
	}

	clear_gl_errors();

	GLenum target = 0;
	GLint previousTexture = 0;
	for (int i = 0; i < 2 && target == 0; ++i)
	{
		glGetIntegerv(targets[i] == GL_TEXTURE_2D ? GL_TEXTURE_BINDING_2D : GL_TEXTURE_BINDING_RECTANGLE,
			&previousTexture);
		glBindTexture(targets[i], glid);

		if (glGetError() == GL_NO_ERROR)
			target = targets[i];
	}

	if (target == 0)
		return TEXTUREREAD_ERROR;

	glPixelStorei(GL_PACK_ALIGNMENT, 4);
	glPixelStorei(GL_PACK_ROW_LENGTH, 0);

	// With a pack buffer bound, the readback is queued on the GPU and the call returns immediately.
	// Jitter stores 4-plane char matrices in textures as BGRA with UNSIGNED_INT_8_8_8_8, so reading
	// back the same way gives the matrix plane order, while the _REV type gives plain BGRA bytes.
	glBindBuffer(GL_PIXEL_PACK_BUFFER, reader->pbos[reader->writeIndex]);
	glGetTexImage(target, 0, GL_BGRA,
		format == TEXTUREREAD_FORMAT_BGRA ? GL_UNSIGNED_INT_8_8_8_8_REV : GL_UNSIGNED_INT_8_8_8_8,
		(void*)0);

	glBindTexture(target, (GLuint)previousTexture);

	const int readIndex = (reader->writeIndex + 1) % NUM_PBOS;
	reader->writeIndex = readIndex;
	if (reader->filledCount < NUM_PBOS)
		++reader->filledCount;

	TextureReadResult result = TEXTUREREAD_PENDING;

	// Map the buffer written two frames ago, which the GPU should have finished with by now
	if (reader->filledCount == NUM_PBOS)
	{
		glBindBuffer(GL_PIXEL_PACK_BUFFER, reader->pbos[readIndex]);

		const unsigned char* src = (const unsigned char*)glMapBuffer(GL_PIXEL_PACK_BUFFER, GL_READ_ONLY);
		if (src != NULL)
		{
			for (long y = 0; y < height; ++y)
			{
				const long dstRow = flip ? height - 1 - y : y;
				memcpy((unsigned char*)dst + dstRow * dstStride, src + y * rowBytes, rowBytes);
			}

			glUnmapBuffer(GL_PIXEL_PACK_BUFFER);
			result = TEXTUREREAD_READY;
		}
		else
		{
			result = TEXTUREREAD_ERROR;
		}
	}

	glBindBuffer(GL_PIXEL_PACK_BUFFER, (GLuint)previousPackBuffer);
	glPixelStorei(GL_PACK_ALIGNMENT, previousPackAlignment);
	glPixelStorei(GL_PACK_ROW_LENGTH, previousPackRowLength);

	return result;
}
