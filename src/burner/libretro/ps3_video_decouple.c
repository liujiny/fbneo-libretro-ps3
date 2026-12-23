#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <GLES/gl.h>
#include <GLES/glext.h>
#include <PSGL/psgl.h>

#ifndef GL_TEXTURE_REFERENCE_BUFFER_SCE
#define GL_TEXTURE_REFERENCE_BUFFER_SCE 0x6040
#endif

#ifdef __cplusplus
extern "C" {
#endif

extern GLvoid* __real_glMapBuffer(GLenum target, GLenum access);
extern GLboolean __real_glUnmapBuffer(GLenum target);
extern void __real_glBufferData(GLenum target, GLsizeiptr size, const GLvoid *data, GLenum usage);
extern PSGLdevice* __real_psglCreateDeviceExtended(const PSGLdeviceParameters *parameters);

static void *s_tex_ref_base = 0;
static bool s_tex_ref_is_mapped = false;
static unsigned long long s_wrap_map_calls = 0;
static unsigned long long s_wrap_unmap_calls = 0;
static bool s_triple_buffering_active = false;
static unsigned s_device_create_calls = 0;

GLvoid* __wrap_glMapBuffer(GLenum target, GLenum access)
{
    if (target == GL_TEXTURE_REFERENCE_BUFFER_SCE) {
        ++s_wrap_map_calls;
        if (!s_tex_ref_is_mapped) {
            /* Map the texture reference buffer once in PSGL and keep it pinned */
            s_tex_ref_base = __real_glMapBuffer(target, access);
            if (s_tex_ref_base != 0) {
                s_tex_ref_is_mapped = true;
            }
        }
        return s_tex_ref_base;
    }
    return __real_glMapBuffer(target, access);
}

GLboolean __wrap_glUnmapBuffer(GLenum target)
{
    if (target == GL_TEXTURE_REFERENCE_BUFFER_SCE) {
        ++s_wrap_unmap_calls;
        /* Enforce store ordering to uncached / write-combining RSX memory */
        __asm__ volatile("eieio" ::: "memory");
        return GL_TRUE;
    }
    return __real_glUnmapBuffer(target);
}

void __wrap_glBufferData(GLenum target, GLsizeiptr size, const GLvoid *data, GLenum usage)
{
    if (target == GL_TEXTURE_REFERENCE_BUFFER_SCE) {
        if (s_tex_ref_is_mapped) {
            __real_glUnmapBuffer(target);
            s_tex_ref_is_mapped = false;
            s_tex_ref_base = 0;
        }
    }
    __real_glBufferData(target, size, data, usage);
}

PSGLdevice* __wrap_psglCreateDeviceExtended(const PSGLdeviceParameters *parameters)
{
    ++s_device_create_calls;
    if (parameters) {
        PSGLdeviceParameters my_params = *parameters;
        my_params.enable |= PSGL_DEVICE_PARAMETERS_BUFFERING_MODE;
        my_params.bufferingMode = PSGL_BUFFERING_MODE_TRIPLE;
        s_triple_buffering_active = true;
        printf("[PSGL DECOUPLE] Overriding bufferingMode to PSGL_BUFFERING_MODE_TRIPLE (enable=0x%x)\n",
               (unsigned)my_params.enable);
        return __real_psglCreateDeviceExtended(&my_params);
    }
    return __real_psglCreateDeviceExtended(parameters);
}

void ps3_video_decouple_get_stats(unsigned long long *maps, unsigned long long *unmaps, void **base)
{
    if (maps) *maps = s_wrap_map_calls;
    if (unmaps) *unmaps = s_wrap_unmap_calls;
    if (base) *base = s_tex_ref_base;
}

bool ps3_video_decouple_is_triple_buffered(void)
{
    return s_triple_buffering_active;
}

#ifdef __cplusplus
}
#endif
