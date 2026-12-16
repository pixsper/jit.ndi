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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__APPLE__)

#define GL_SILENCE_DEPRECATION
#include <OpenGL/OpenGL.h>
#include <OpenGL/gl.h>
#include <dlfcn.h>

#define CURRENT_GL_CONTEXT() ((void*)CGLGetCurrentContext())

static void* get_gl_proc(const char* name)
{
	return dlsym(RTLD_DEFAULT, name);
}

#elif defined(_WIN32)

#include <windows.h>
#include <GL/gl.h>

#define CURRENT_GL_CONTEXT() ((void*)wglGetCurrentContext())

typedef char GLchar;
typedef ptrdiff_t GLsizeiptr;

static void* get_gl_proc(const char* name)
{
	void* proc = (void*)wglGetProcAddress(name);

	// Some drivers return small integers rather than NULL on failure
	if (proc == (void*)1 || proc == (void*)2 || proc == (void*)3 || proc == (void*)-1)
		return NULL;

	return proc;
}

#else
#error "Unsupported platform"
#endif

#ifndef APIENTRY
#define APIENTRY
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
#ifndef GL_RGBA8
#define GL_RGBA8 0x8058
#endif
#ifndef GL_TEXTURE0
#define GL_TEXTURE0 0x84C0
#endif
#ifndef GL_ACTIVE_TEXTURE
#define GL_ACTIVE_TEXTURE 0x84E0
#endif
#ifndef GL_TEXTURE_RECTANGLE
#define GL_TEXTURE_RECTANGLE 0x84F5
#endif
#ifndef GL_TEXTURE_BINDING_RECTANGLE
#define GL_TEXTURE_BINDING_RECTANGLE 0x84F6
#endif
#ifndef GL_ARRAY_BUFFER
#define GL_ARRAY_BUFFER 0x8892
#endif
#ifndef GL_ARRAY_BUFFER_BINDING
#define GL_ARRAY_BUFFER_BINDING 0x8894
#endif
#ifndef GL_STATIC_DRAW
#define GL_STATIC_DRAW 0x88E4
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
#ifndef GL_VERTEX_ATTRIB_ARRAY_ENABLED
#define GL_VERTEX_ATTRIB_ARRAY_ENABLED 0x8622
#endif
#ifndef GL_FRAGMENT_SHADER
#define GL_FRAGMENT_SHADER 0x8B30
#endif
#ifndef GL_VERTEX_SHADER
#define GL_VERTEX_SHADER 0x8B31
#endif
#ifndef GL_COMPILE_STATUS
#define GL_COMPILE_STATUS 0x8B81
#endif
#ifndef GL_LINK_STATUS
#define GL_LINK_STATUS 0x8B82
#endif
#ifndef GL_CURRENT_PROGRAM
#define GL_CURRENT_PROGRAM 0x8B8D
#endif
#ifndef GL_FRAMEBUFFER
#define GL_FRAMEBUFFER 0x8D40
#endif
#ifndef GL_READ_FRAMEBUFFER
#define GL_READ_FRAMEBUFFER 0x8CA8
#endif
#ifndef GL_DRAW_FRAMEBUFFER
#define GL_DRAW_FRAMEBUFFER 0x8CA9
#endif
#ifndef GL_DRAW_FRAMEBUFFER_BINDING
#define GL_DRAW_FRAMEBUFFER_BINDING 0x8CA6
#endif
#ifndef GL_READ_FRAMEBUFFER_BINDING
#define GL_READ_FRAMEBUFFER_BINDING 0x8CAA
#endif
#ifndef GL_COLOR_ATTACHMENT0
#define GL_COLOR_ATTACHMENT0 0x8CE0
#endif
#ifndef GL_FRAMEBUFFER_COMPLETE
#define GL_FRAMEBUFFER_COMPLETE 0x8CD5
#endif
#ifndef GL_VERTEX_ARRAY_BINDING
#define GL_VERTEX_ARRAY_BINDING 0x85B5
#endif
#ifndef GL_MAJOR_VERSION
#define GL_MAJOR_VERSION 0x821B
#endif
#ifndef GL_CONTEXT_PROFILE_MASK
#define GL_CONTEXT_PROFILE_MASK 0x9126
#endif
#ifndef GL_CONTEXT_CORE_PROFILE_BIT
#define GL_CONTEXT_CORE_PROFILE_BIT 0x00000001
#endif
#ifndef GL_ALPHA_TEST
#define GL_ALPHA_TEST 0x0BC0
#endif

// Functions beyond OpenGL 1.1 are loaded at runtime, as opengl32.dll on Windows doesn't export them.
// The same function is used on macOS to avoid mixing the legacy and core profile headers.
#define GL_FUNCTIONS(X) \
	X(void, GenBuffers, (GLsizei n, GLuint* buffers)) \
	X(void, DeleteBuffers, (GLsizei n, const GLuint* buffers)) \
	X(void, BindBuffer, (GLenum target, GLuint buffer)) \
	X(void, BufferData, (GLenum target, GLsizeiptr size, const void* data, GLenum usage)) \
	X(void*, MapBuffer, (GLenum target, GLenum access)) \
	X(GLboolean, UnmapBuffer, (GLenum target)) \
	X(void, ActiveTexture, (GLenum texture)) \
	X(GLuint, CreateShader, (GLenum type)) \
	X(void, ShaderSource, (GLuint shader, GLsizei count, const GLchar* const* string, const GLint* length)) \
	X(void, CompileShader, (GLuint shader)) \
	X(void, GetShaderiv, (GLuint shader, GLenum pname, GLint* params)) \
	X(void, GetShaderInfoLog, (GLuint shader, GLsizei bufSize, GLsizei* length, GLchar* infoLog)) \
	X(void, DeleteShader, (GLuint shader)) \
	X(GLuint, CreateProgram, (void)) \
	X(void, AttachShader, (GLuint program, GLuint shader)) \
	X(void, BindAttribLocation, (GLuint program, GLuint index, const GLchar* name)) \
	X(void, LinkProgram, (GLuint program)) \
	X(void, GetProgramiv, (GLuint program, GLenum pname, GLint* params)) \
	X(void, GetProgramInfoLog, (GLuint program, GLsizei bufSize, GLsizei* length, GLchar* infoLog)) \
	X(void, DeleteProgram, (GLuint program)) \
	X(void, UseProgram, (GLuint program)) \
	X(GLint, GetUniformLocation, (GLuint program, const GLchar* name)) \
	X(void, Uniform1i, (GLint location, GLint v0)) \
	X(void, Uniform2f, (GLint location, GLfloat v0, GLfloat v1)) \
	X(void, Uniform3f, (GLint location, GLfloat v0, GLfloat v1, GLfloat v2)) \
	X(void, GetVertexAttribiv, (GLuint index, GLenum pname, GLint* params)) \
	X(void, EnableVertexAttribArray, (GLuint index)) \
	X(void, DisableVertexAttribArray, (GLuint index)) \
	X(void, VertexAttribPointer, (GLuint index, GLint size, GLenum type, GLboolean normalized, GLsizei stride, const void* pointer)) \
	X(void, GenFramebuffers, (GLsizei n, GLuint* framebuffers)) \
	X(void, DeleteFramebuffers, (GLsizei n, const GLuint* framebuffers)) \
	X(void, BindFramebuffer, (GLenum target, GLuint framebuffer)) \
	X(void, FramebufferTexture2D, (GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level)) \
	X(GLenum, CheckFramebufferStatus, (GLenum target))

// Only needed, and only guaranteed to exist, in core profile contexts
#define GL_CORE_FUNCTIONS(X) \
	X(void, GenVertexArrays, (GLsizei n, GLuint* arrays)) \
	X(void, DeleteVertexArrays, (GLsizei n, const GLuint* arrays)) \
	X(void, BindVertexArray, (GLuint array))

#define DECLARE_GL_FUNCTION(ret, name, args) \
	typedef ret (APIENTRY* PFN_gl##name) args; \
	static PFN_gl##name p_gl##name;
GL_FUNCTIONS(DECLARE_GL_FUNCTION)
GL_CORE_FUNCTIONS(DECLARE_GL_FUNCTION)

#define LOAD_GL_FUNCTION(ret, name, args) \
	p_gl##name = (PFN_gl##name)get_gl_proc("gl" #name); \
	if (p_gl##name == NULL) return 0;

static int load_gl_functions(void)
{
	static int loaded = 0;

	if (!loaded)
	{
		GL_FUNCTIONS(LOAD_GL_FUNCTION)
		loaded = 1;
	}

	return loaded;
}

static int load_gl_core_functions(void)
{
	static int loaded = 0;

	if (!loaded)
	{
		GL_CORE_FUNCTIONS(LOAD_GL_FUNCTION)
		loaded = 1;
	}

	return loaded;
}

// Three buffers give the GPU two frames to finish each readback before it is mapped
#define NUM_PBOS 3

enum
{
	UNIFORM_SOURCE,
	UNIFORM_SCALE,
	UNIFORM_LUMA,
	UNIFORM_CHROMA_SCALE,
	NUM_UNIFORMS
};

struct _jit_ndi_texture_reader
{
	void* context;
	int isCoreProfile;
	int useVertexArray;

	GLuint pbos[NUM_PBOS];
	long width;
	long height;
	TextureReadFormat format;
	int writeIndex;
	int filledCount;

	// UYVY conversion resources, indexed by whether the source is a rectangle texture
	GLuint programs[2];
	GLint uniforms[2][NUM_UNIFORMS];
	GLuint framebuffer;
	GLuint framebufferTexture;
	GLuint vertexBuffer;
	GLuint vertexArray;

	char error[1024];
};

static void set_error(jit_ndi_texture_reader* reader, const char* message, const char* detail)
{
	snprintf(reader->error, sizeof(reader->error), "%s%s%s", message, detail ? ": " : "", detail ? detail : "");
}

jit_ndi_texture_reader* jit_ndi_texture_reader_new(void)
{
	return (jit_ndi_texture_reader*)calloc(1, sizeof(jit_ndi_texture_reader));
}

static void delete_resources(jit_ndi_texture_reader* reader)
{
	// Objects can only be deleted from their own context. If another context is current, they are
	// released when their context is destroyed.
	if (reader->context != NULL && reader->context == CURRENT_GL_CONTEXT() && load_gl_functions())
	{
		if (reader->pbos[0] != 0)
			p_glDeleteBuffers(NUM_PBOS, reader->pbos);

		for (int i = 0; i < 2; ++i)
		{
			if (reader->programs[i] != 0)
				p_glDeleteProgram(reader->programs[i]);
		}

		if (reader->framebuffer != 0)
			p_glDeleteFramebuffers(1, &reader->framebuffer);
		if (reader->framebufferTexture != 0)
			glDeleteTextures(1, &reader->framebufferTexture);
		if (reader->vertexBuffer != 0)
			p_glDeleteBuffers(1, &reader->vertexBuffer);
		if (reader->vertexArray != 0 && load_gl_core_functions())
			p_glDeleteVertexArrays(1, &reader->vertexArray);
	}

	memset(reader->pbos, 0, sizeof(reader->pbos));
	memset(reader->programs, 0, sizeof(reader->programs));
	reader->framebuffer = 0;
	reader->framebufferTexture = 0;
	reader->vertexBuffer = 0;
	reader->vertexArray = 0;
	reader->useVertexArray = 0;
	reader->context = NULL;
	reader->writeIndex = 0;
	reader->filledCount = 0;
}

void jit_ndi_texture_reader_free(jit_ndi_texture_reader* reader)
{
	if (reader == NULL)
		return;

	delete_resources(reader);
	free(reader);
}

int jit_ndi_texture_reader_has_context(void)
{
	return CURRENT_GL_CONTEXT() != NULL;
}

const char* jit_ndi_texture_reader_get_error(jit_ndi_texture_reader* reader)
{
	return reader != NULL ? reader->error : "";
}

static void clear_gl_errors(void)
{
	for (int i = 0; i < 16 && glGetError() != GL_NO_ERROR; ++i)
	{
	}
}

static int is_gl3_or_later(void)
{
	const char* version = (const char*)glGetString(GL_VERSION);
	return version != NULL && version[0] >= '3' && version[0] <= '9';
}

static int is_core_profile(void)
{
	if (!is_gl3_or_later())
		return 0;

	// Profile mask was added in 3.2, earlier versions are never core profiles
	clear_gl_errors();
	GLint mask = 0;
	glGetIntegerv(GL_CONTEXT_PROFILE_MASK, &mask);

	return glGetError() == GL_NO_ERROR && (mask & GL_CONTEXT_CORE_PROFILE_BIT) != 0;
}

// --------------------------------------------------------------------------------
// RGB to UYVY conversion

// Core profile contexts need GLSL 1.50, legacy contexts (Max's original OpenGL engine) GLSL 1.20
static const char* coreVertexHeader =
	"#version 150\n"
	"#define ATTRIBUTE in\n";

static const char* coreFragmentHeader =
	"#version 150\n"
	"out vec4 fragColor;\n"
	"#define FRAG_COLOR fragColor\n";

static const char* legacyVertexHeader =
	"#version 120\n"
	"#define ATTRIBUTE attribute\n";

static const char* legacyFragmentHeader =
	"#version 120\n"
	"#extension GL_ARB_texture_rectangle : enable\n"
	"#define FRAG_COLOR gl_FragColor\n";

// FETCH(p) reads the source pixel at p, given in pixels. GLSL 1.50 reads exact texels with texelFetch,
// avoiding the source's filtering and mipmaps. GLSL 1.20 samples instead, at pixel centers, which is
// exact unless a 2D source has mipmapping enabled.
static const char* coreRectangleSampler =
	"uniform sampler2DRect source;\n"
	"#define FETCH(p) texelFetch(source, ivec2(p))\n";

static const char* core2DSampler =
	"uniform sampler2D source;\n"
	"#define FETCH(p) texelFetch(source, ivec2(p), 0)\n";

static const char* legacyRectangleSampler =
	"uniform sampler2DRect source;\n"
	"#define FETCH(p) texture2DRect(source, p)\n";

static const char* legacy2DSampler =
	"uniform sampler2D source;\n"
	"uniform vec2 scale;\n"
	"#define FETCH(p) texture2D(source, (p) * scale)\n";

static const char* vertexSource =
	"ATTRIBUTE vec2 position;\n"
	"void main() { gl_Position = vec4(position, 0.0, 1.0); }\n";

// Each output pixel packs two source pixels as U, Y0, V, Y1 in 8-bit video range. Chroma is the
// average of the pair.
static const char* fragmentSource =
	"uniform vec3 luma;\n"
	"uniform vec2 chromaScale;\n"
	"void main()\n"
	"{\n"
	"	vec2 p = vec2(floor(gl_FragCoord.x) * 2.0 + 0.5, gl_FragCoord.y);\n"
	"	vec3 a = FETCH(p).rgb;\n"
	"	vec3 b = FETCH(p + vec2(1.0, 0.0)).rgb;\n"
	"	vec3 c = (a + b) * 0.5;\n"
	"	float yc = dot(c, luma);\n"
	"	FRAG_COLOR = vec4(\n"
	"		128.0 / 255.0 + (c.b - yc) * chromaScale.x * (224.0 / 255.0),\n"
	"		16.0 / 255.0 + dot(a, luma) * (219.0 / 255.0),\n"
	"		128.0 / 255.0 + (c.r - yc) * chromaScale.y * (224.0 / 255.0),\n"
	"		16.0 / 255.0 + dot(b, luma) * (219.0 / 255.0));\n"
	"}\n";

static GLuint compile_shader(jit_ndi_texture_reader* reader, GLenum type, const char* const* sources, GLsizei count)
{
	GLuint shader = p_glCreateShader(type);
	p_glShaderSource(shader, count, sources, NULL);
	p_glCompileShader(shader);

	GLint status = 0;
	p_glGetShaderiv(shader, GL_COMPILE_STATUS, &status);
	if (!status)
	{
		char log[768] = "";
		p_glGetShaderInfoLog(shader, sizeof(log), NULL, log);
		set_error(reader, type == GL_VERTEX_SHADER ? "Vertex shader failed to compile" : "Fragment shader failed to compile", log);
		p_glDeleteShader(shader);
		return 0;
	}

	return shader;
}

static GLuint create_program(jit_ndi_texture_reader* reader, int rectangle)
{
	const char* sampler = reader->isCoreProfile
		? (rectangle ? coreRectangleSampler : core2DSampler)
		: (rectangle ? legacyRectangleSampler : legacy2DSampler);

	const char* vertexSources[] = { reader->isCoreProfile ? coreVertexHeader : legacyVertexHeader, vertexSource };
	const char* fragmentSources[] = { reader->isCoreProfile ? coreFragmentHeader : legacyFragmentHeader, sampler, fragmentSource };

	GLuint vertexShader = compile_shader(reader, GL_VERTEX_SHADER, vertexSources, 2);
	if (vertexShader == 0)
		return 0;

	GLuint fragmentShader = compile_shader(reader, GL_FRAGMENT_SHADER, fragmentSources, 3);
	if (fragmentShader == 0)
	{
		p_glDeleteShader(vertexShader);
		return 0;
	}

	GLuint program = p_glCreateProgram();
	p_glAttachShader(program, vertexShader);
	p_glAttachShader(program, fragmentShader);
	p_glBindAttribLocation(program, 0, "position");
	p_glLinkProgram(program);

	// Shaders are kept alive by the program until it is deleted
	p_glDeleteShader(vertexShader);
	p_glDeleteShader(fragmentShader);

	GLint status = 0;
	p_glGetProgramiv(program, GL_LINK_STATUS, &status);
	if (!status)
	{
		char log[768] = "";
		p_glGetProgramInfoLog(program, sizeof(log), NULL, log);
		set_error(reader, "Shader program failed to link", log);
		p_glDeleteProgram(program);
		return 0;
	}

	reader->uniforms[rectangle][UNIFORM_SOURCE] = p_glGetUniformLocation(program, "source");
	reader->uniforms[rectangle][UNIFORM_SCALE] = p_glGetUniformLocation(program, "scale");
	reader->uniforms[rectangle][UNIFORM_LUMA] = p_glGetUniformLocation(program, "luma");
	reader->uniforms[rectangle][UNIFORM_CHROMA_SCALE] = p_glGetUniformLocation(program, "chromaScale");

	return program;
}

static int create_conversion_resources(jit_ndi_texture_reader* reader)
{
	// Core profiles can't draw without a vertex array object. Use one in any OpenGL 3 context, so
	// that drawing doesn't change the attribute setup of a vertex array object Jitter has bound.
	reader->useVertexArray = is_gl3_or_later() && load_gl_core_functions();

	if (reader->isCoreProfile && !reader->useVertexArray)
	{
		set_error(reader, "OpenGL vertex array functions are unavailable", NULL);
		return 0;
	}

	GLint previousTexture = 0, previousArrayBuffer = 0, previousFramebuffer = 0;
	glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture);
	glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &previousArrayBuffer);
	glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &previousFramebuffer);

	// Half-width target, each pixel holding two source pixels as U, Y0, V, Y1
	glGenTextures(1, &reader->framebufferTexture);
	glBindTexture(GL_TEXTURE_2D, reader->framebufferTexture);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, (GLsizei)(reader->width / 2), (GLsizei)reader->height, 0,
		GL_RGBA, GL_UNSIGNED_BYTE, NULL);
	glBindTexture(GL_TEXTURE_2D, (GLuint)previousTexture);

	p_glGenFramebuffers(1, &reader->framebuffer);
	p_glBindFramebuffer(GL_DRAW_FRAMEBUFFER, reader->framebuffer);
	p_glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, reader->framebufferTexture, 0);
	const GLenum status = p_glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER);
	p_glBindFramebuffer(GL_DRAW_FRAMEBUFFER, (GLuint)previousFramebuffer);

	if (status != GL_FRAMEBUFFER_COMPLETE)
	{
		set_error(reader, "UYVY conversion framebuffer is incomplete", NULL);
		return 0;
	}

	// A single triangle covering the whole viewport
	static const GLfloat vertices[] = { -1.0f, -1.0f, 3.0f, -1.0f, -1.0f, 3.0f };
	p_glGenBuffers(1, &reader->vertexBuffer);
	p_glBindBuffer(GL_ARRAY_BUFFER, reader->vertexBuffer);
	p_glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

	if (reader->useVertexArray)
	{
		GLint previousVertexArray = 0;
		glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &previousVertexArray);

		p_glGenVertexArrays(1, &reader->vertexArray);
		p_glBindVertexArray(reader->vertexArray);
		p_glEnableVertexAttribArray(0);
		p_glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, (void*)0);

		p_glBindVertexArray((GLuint)previousVertexArray);
	}

	p_glBindBuffer(GL_ARRAY_BUFFER, (GLuint)previousArrayBuffer);

	return 1;
}

static void get_colorimetry(TextureReadColorimetry colorimetry, float* kr, float* kb)
{
	switch (colorimetry)
	{
	case TEXTUREREAD_COLORIMETRY_BT601: *kr = 0.299f; *kb = 0.114f; break;
	default: case TEXTUREREAD_COLORIMETRY_BT709: *kr = 0.2126f; *kb = 0.0722f; break;
	case TEXTUREREAD_COLORIMETRY_BT2020: *kr = 0.2627f; *kb = 0.0593f; break;
	}
}

// Draws the source texture, which must be bound to texture unit 0, into the conversion framebuffer.
// Saves and restores all state it changes, as it runs in the middle of Jitter's rendering.
static int draw_conversion(jit_ndi_texture_reader* reader, int rectangle, TextureReadColorimetry colorimetry)
{
	if (reader->programs[rectangle] == 0)
	{
		reader->programs[rectangle] = create_program(reader, rectangle);
		if (reader->programs[rectangle] == 0)
			return 0;
	}

	const GLint* uniforms = reader->uniforms[rectangle];

	GLint previousProgram = 0, previousDrawFramebuffer = 0, previousArrayBuffer = 0, previousVertexArray = 0;
	GLint previousViewport[4] = { 0, 0, 0, 0 };
	GLboolean previousColorMask[4] = { GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE };
	GLint previousAttribEnabled = 0;

	glGetIntegerv(GL_CURRENT_PROGRAM, &previousProgram);
	glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &previousDrawFramebuffer);
	glGetIntegerv(GL_VIEWPORT, previousViewport);
	glGetBooleanv(GL_COLOR_WRITEMASK, previousColorMask);

	const GLenum capabilities[] = { GL_BLEND, GL_DEPTH_TEST, GL_STENCIL_TEST, GL_SCISSOR_TEST, GL_CULL_FACE, GL_ALPHA_TEST };
	const int numCapabilities = reader->isCoreProfile ? 5 : 6; // Alpha test doesn't exist in core profiles
	GLboolean previousCapabilities[6];
	for (int i = 0; i < numCapabilities; ++i)
	{
		previousCapabilities[i] = glIsEnabled(capabilities[i]);
		glDisable(capabilities[i]);
	}

	p_glBindFramebuffer(GL_DRAW_FRAMEBUFFER, reader->framebuffer);
	glViewport(0, 0, (GLsizei)(reader->width / 2), (GLsizei)reader->height);
	glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

	float kr, kb;
	get_colorimetry(colorimetry, &kr, &kb);

	p_glUseProgram(reader->programs[rectangle]);
	p_glUniform1i(uniforms[UNIFORM_SOURCE], 0);
	// Only used when sampling 2D textures, which take normalized coordinates. Unused uniforms have
	// location -1, which glUniform ignores.
	p_glUniform2f(uniforms[UNIFORM_SCALE], 1.0f / (float)reader->width, 1.0f / (float)reader->height);
	p_glUniform3f(uniforms[UNIFORM_LUMA], kr, 1.0f - kr - kb, kb);
	p_glUniform2f(uniforms[UNIFORM_CHROMA_SCALE], 0.5f / (1.0f - kb), 0.5f / (1.0f - kr));

	if (reader->useVertexArray)
	{
		glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &previousVertexArray);
		p_glBindVertexArray(reader->vertexArray);
	}
	else
	{
		glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &previousArrayBuffer);
		p_glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_ENABLED, &previousAttribEnabled);

		p_glBindBuffer(GL_ARRAY_BUFFER, reader->vertexBuffer);
		p_glEnableVertexAttribArray(0);
		p_glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, (void*)0);
	}

	glDrawArrays(GL_TRIANGLES, 0, 3);

	if (reader->useVertexArray)
	{
		p_glBindVertexArray((GLuint)previousVertexArray);
	}
	else
	{
		if (!previousAttribEnabled)
			p_glDisableVertexAttribArray(0);
		p_glBindBuffer(GL_ARRAY_BUFFER, (GLuint)previousArrayBuffer);
	}

	p_glUseProgram((GLuint)previousProgram);

	for (int i = 0; i < numCapabilities; ++i)
	{
		if (previousCapabilities[i])
			glEnable(capabilities[i]);
	}

	glColorMask(previousColorMask[0], previousColorMask[1], previousColorMask[2], previousColorMask[3]);
	glViewport(previousViewport[0], previousViewport[1], previousViewport[2], previousViewport[3]);
	p_glBindFramebuffer(GL_DRAW_FRAMEBUFFER, (GLuint)previousDrawFramebuffer);

	return 1;
}

// --------------------------------------------------------------------------------

TextureReadResult jit_ndi_texture_reader_read(jit_ndi_texture_reader* reader,
	unsigned int glid, int rectangle, long width, long height, TextureReadFormat format,
	TextureReadColorimetry colorimetry, void* dst, long dstStride, int flip)
{
	if (reader == NULL)
		return TEXTUREREAD_ERROR;

	void* context = CURRENT_GL_CONTEXT();

	if (context == NULL)
	{
		set_error(reader, "No OpenGL context is current", NULL);
		return TEXTUREREAD_ERROR;
	}

	if (glid == 0 || width <= 0 || height <= 0 || (format == TEXTUREREAD_FORMAT_UYVY && width % 2 != 0))
	{
		set_error(reader, "Invalid texture", NULL);
		return TEXTUREREAD_ERROR;
	}

	if (!load_gl_functions())
	{
		set_error(reader, "OpenGL 2.1 or later with framebuffer objects is required", NULL);
		return TEXTUREREAD_ERROR;
	}

	const long rowBytes = format == TEXTUREREAD_FORMAT_UYVY ? width * 2 : width * 4;
	const GLsizeiptr bufferSize = (GLsizeiptr)rowBytes * height;

	if (context != reader->context || width != reader->width || height != reader->height || format != reader->format)
	{
		delete_resources(reader);

		reader->context = context;
		reader->isCoreProfile = is_core_profile();
		reader->width = width;
		reader->height = height;
		reader->format = format;

		GLint previousPackBuffer = 0;
		glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING, &previousPackBuffer);

		p_glGenBuffers(NUM_PBOS, reader->pbos);
		for (int i = 0; i < NUM_PBOS; ++i)
		{
			p_glBindBuffer(GL_PIXEL_PACK_BUFFER, reader->pbos[i]);
			p_glBufferData(GL_PIXEL_PACK_BUFFER, bufferSize, NULL, GL_STREAM_READ);
		}

		p_glBindBuffer(GL_PIXEL_PACK_BUFFER, (GLuint)previousPackBuffer);

		if (format == TEXTUREREAD_FORMAT_UYVY && !create_conversion_resources(reader))
		{
			delete_resources(reader);
			return TEXTUREREAD_ERROR;
		}
	}

	GLint previousActiveTexture = GL_TEXTURE0;
	glGetIntegerv(GL_ACTIVE_TEXTURE, &previousActiveTexture);
	p_glActiveTexture(GL_TEXTURE0);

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
	{
		p_glActiveTexture((GLenum)previousActiveTexture);
		set_error(reader, "Unable to bind texture", NULL);
		return TEXTUREREAD_ERROR;
	}

	GLint previousPackBuffer = 0, previousPackAlignment = 4, previousPackRowLength = 0;
	glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING, &previousPackBuffer);
	glGetIntegerv(GL_PACK_ALIGNMENT, &previousPackAlignment);
	glGetIntegerv(GL_PACK_ROW_LENGTH, &previousPackRowLength);

	glPixelStorei(GL_PACK_ALIGNMENT, 4);
	glPixelStorei(GL_PACK_ROW_LENGTH, 0);

	int ok = 1;

	if (format == TEXTUREREAD_FORMAT_UYVY)
	{
		ok = draw_conversion(reader, target == GL_TEXTURE_RECTANGLE, colorimetry);

		if (ok)
		{
			// With a pack buffer bound, the readback is queued on the GPU and the call returns immediately
			GLint previousReadFramebuffer = 0;
			glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &previousReadFramebuffer);

			p_glBindFramebuffer(GL_READ_FRAMEBUFFER, reader->framebuffer);
			p_glBindBuffer(GL_PIXEL_PACK_BUFFER, reader->pbos[reader->writeIndex]);
			glReadPixels(0, 0, (GLsizei)(width / 2), (GLsizei)height, GL_RGBA, GL_UNSIGNED_BYTE, (void*)0);

			p_glBindFramebuffer(GL_READ_FRAMEBUFFER, (GLuint)previousReadFramebuffer);
		}
	}
	else
	{
		// Jitter stores 4-plane char matrices in textures as BGRA with UNSIGNED_INT_8_8_8_8, so reading
		// back the same way gives the matrix plane order, while the _REV type gives plain BGRA bytes.
		p_glBindBuffer(GL_PIXEL_PACK_BUFFER, reader->pbos[reader->writeIndex]);
		glGetTexImage(target, 0, GL_BGRA,
			format == TEXTUREREAD_FORMAT_BGRA ? GL_UNSIGNED_INT_8_8_8_8_REV : GL_UNSIGNED_INT_8_8_8_8,
			(void*)0);
	}

	glBindTexture(target, (GLuint)previousTexture);
	p_glActiveTexture((GLenum)previousActiveTexture);

	TextureReadResult result = ok ? TEXTUREREAD_PENDING : TEXTUREREAD_ERROR;

	if (ok)
	{
		const int readIndex = (reader->writeIndex + 1) % NUM_PBOS;
		reader->writeIndex = readIndex;
		if (reader->filledCount < NUM_PBOS)
			++reader->filledCount;

		// Map the buffer written two frames ago, which the GPU should have finished with by now
		if (reader->filledCount == NUM_PBOS)
		{
			p_glBindBuffer(GL_PIXEL_PACK_BUFFER, reader->pbos[readIndex]);

			const unsigned char* src = (const unsigned char*)p_glMapBuffer(GL_PIXEL_PACK_BUFFER, GL_READ_ONLY);
			if (src != NULL)
			{
				for (long y = 0; y < height; ++y)
				{
					const long dstRow = flip ? height - 1 - y : y;
					memcpy((unsigned char*)dst + dstRow * dstStride, src + y * rowBytes, rowBytes);
				}

				p_glUnmapBuffer(GL_PIXEL_PACK_BUFFER);
				result = TEXTUREREAD_READY;
			}
			else
			{
				set_error(reader, "Unable to map pixel buffer", NULL);
				result = TEXTUREREAD_ERROR;
			}
		}
	}

	p_glBindBuffer(GL_PIXEL_PACK_BUFFER, (GLuint)previousPackBuffer);
	glPixelStorei(GL_PACK_ALIGNMENT, previousPackAlignment);
	glPixelStorei(GL_PACK_ROW_LENGTH, previousPackRowLength);

	return result;
}
