// Copyright 2017 OpenSWE1R Maintainers
// Licensed under GPLv2 or any later version
// Refer to the included LICENSE.txt file.

#ifndef __OPENSWE1R_GL_RENDERER_H__
#define __OPENSWE1R_GL_RENDERER_H__

#if defined(OPENSWE1R_GLES)

// GL_OES_vertex_array_object / GL_OES_required_internalformat are core in GLES3.
#define GL_GLEXT_PROTOTYPES 1
#include <GLES3/gl3.h>
#include <GLES3/gl3ext.h>

// Tokens not present in GLES3 core; defined so the existing desktop-style call
// sites keep compiling. The underlying uploads are swizzled on the CPU before
// being handed to glTexImage2D with a GLES-native (format, type) pair.
#ifndef GL_BGR
#define GL_BGR 0x80E0
#endif
#ifndef GL_BGRA
#define GL_BGRA 0x80E1
#endif
#ifndef GL_UNSIGNED_SHORT_5_6_5_REV
#define GL_UNSIGNED_SHORT_5_6_5_REV 0x8364
#endif
#ifndef GL_UNSIGNED_SHORT_1_5_5_5_REV
#define GL_UNSIGNED_SHORT_1_5_5_5_REV 0x8366
#endif
#ifndef GL_UNSIGNED_SHORT_4_4_4_4_REV
#define GL_UNSIGNED_SHORT_4_4_4_4_REV 0x8365
#endif

// Internal formats: GL_RGB8/GL_RGBA8 require GL_OES_required_internalformat,
// present on Mali. Keep the tokens so call sites compile; they map identically
// to the sized-internal-format values defined by the extension.
#ifndef GL_RGB8
#define GL_RGB8 0x8051
#endif
#ifndef GL_RGBA8
#define GL_RGBA8 0x8058
#endif

// GL_KHR_debug is exposed in GLES3 as GL_KHR_debug. We #define the tokens so
// glDebugMessageInsert callers compile, but they are routed to a no-op below.
#ifndef GL_DEBUG_SOURCE_APPLICATION
#define GL_DEBUG_SOURCE_APPLICATION 0x824A
#endif
#ifndef GL_DEBUG_TYPE_MARKER
#define GL_DEBUG_TYPE_MARKER 0x8268
#endif
#ifndef GL_DEBUG_SEVERITY_NOTIFICATION
#define GL_DEBUG_SEVERITY_NOTIFICATION 0x826B
#endif

// GL_POLYGON is not in GLES, but the call site is already inside #if 0.
#ifndef GL_LINE
#define GL_LINE 0x1B01
#endif

// glPolygonMode does not exist in GLES; gate the call at the call site with
// !OPENSWE1R_GLES instead of providing a stub.
#define OPENSWE1R_HAVE_POLYGON_MODE 0

// glDebugMessageInsert is core in desktop GL 4.3 and via GL_KHR_debug on GLES3
// (Mali exposes it). To stay portable we no-op it; lower-end GLES3 stacks may
// not export the symbol at link time.
static inline void openswe1r_glDebugMessageInsert(int source, int type, int id, int severity, int len, const char* buf) {
  (void)source; (void)type; (void)id; (void)severity; (void)len; (void)buf;
}
#define glDebugMessageInsert(...) openswe1r_glDebugMessageInsert(__VA_ARGS__)

#else

#include <GL/glew.h>
#define OPENSWE1R_HAVE_POLYGON_MODE 1

#endif

#endif