/* Exact RSX backend: main-thread PSGL, native VRAM shadow, fixed mapped buffers. */
#ifndef FBNEO_EPIC12_GPU_PS3_EXACT_H
#define FBNEO_EPIC12_GPU_PS3_EXACT_H
#include <PSGL/psgl.h>
#include <GLES/gl.h>
#include <GLES/glext.h>
#include <Cg/cg.h>
#include <Cg/cgGL.h>
#include <sys/sys_time.h>
#include "epic12_gpu_cache.h"
#include "epic12_gpu_shaders.h"
#include "epic12_rsx_exact_shaders.h"

extern "C" void __real_psglInit(const PSGLinitOptions *);
extern "C" void __wrap_psglInit(const PSGLinitOptions *in)
{
    PSGLinitOptions opts={0};if(in)opts=*in;
    opts.enable|=PSGL_INIT_HOST_MEMORY_SIZE;opts.hostMemorySize=4*1024*1024;
    __real_psglInit(&opts);
}
struct Epic12RsxExact {
    enum {SOURCE_PBO,DEST_PBO,READ_PBO,VERTS,INDICES,COPY_VERTS,ATLAS_STORAGE,TARGET_STORAGE,BUFFER_COUNT};
    enum {ATLAS,TARGET,SNAPSHOT,PAGE};
    enum {MAX_RECTS=4096,MAX_VERTS=MAX_RECTS*4};
    bool ready,failed;PSGLcontext *context;PSGLdevice *device;
    CGcontext cg;CGprogram vp,fp,copy,source;
    CGparameter p,uv,tint,mode,scale;
    GLuint tex[4],buf[BUFFER_COUNT],fbo[2];
    Epic12GpuPageCache cache;
    unsigned offsets[4097];
    unsigned long long batches,groups,snapshots,pages,pixels,failures,no_context;
    unsigned long long shadow_pixels,shadow_mismatch,elapsed_us;
    Epic12RsxExact():ready(false),failed(false),context(NULL),device(NULL),cg(NULL),vp(NULL),fp(NULL),copy(NULL),source(NULL),
      batches(0),groups(0),snapshots(0),pages(0),pixels(0),failures(0),no_context(0),shadow_pixels(0),shadow_mismatch(0),elapsed_us(0) {
        memset(tex,0,sizeof(tex));memset(buf,0,sizeof(buf));memset(fbo,0,sizeof(fbo));
    }
};
static Epic12RsxExact rsx;
#if EPIC12_RSX_PHASE_PROFILE
extern "C" { int epic12_rsx_phase_active=0; unsigned epic12_rsx_phase_frames=0; }
static unsigned long long rsx_phase_us[11]={0},rsx_phase_batches=0,rsx_phase_pages=0;
struct RsxPhaseTimer {
    bool active;uint64_t last;
    RsxPhaseTimer():active(epic12_rsx_phase_active!=0),last(active?sys_time_get_system_time():0){}
    void mark(int phase){if(active){uint64_t now=sys_time_get_system_time();rsx_phase_us[phase]+=now-last;last=now;}}
};
#define RSX_PHASE(n) phaseTimer.mark(n)
#else
#define RSX_PHASE(n) ((void)0)
#endif

struct Epic12RsxScope {
    PSGLcontext *previous;PSGLdevice *device;bool active;
    Epic12RsxScope():previous(psglGetCurrentContext()),device(psglGetCurrentDevice()),active(false) {
        if(!previous || !device)return;
        if(rsx.device && rsx.device!=device)return;
        if(!rsx.context){rsx.context=psglCreateContext();rsx.device=device;}
        if(!rsx.context)return;
        psglMakeCurrent(rsx.context,device);active=true;
    }
    ~Epic12RsxScope(){if(active)psglMakeCurrent(previous,device);}
};
static void rsx_arrays(GLuint buffer) {
    glBindBuffer(GL_ARRAY_BUFFER,buffer);
    cgGLSetParameterPointer(rsx.p,2,GL_FLOAT,sizeof(Epic12GpuVertex),(const void*)0);
    cgGLSetParameterPointer(rsx.uv,2,GL_FLOAT,sizeof(Epic12GpuVertex),(const void*)(2*sizeof(float)));
    cgGLSetParameterPointer(rsx.tint,4,GL_FLOAT,sizeof(Epic12GpuVertex),(const void*)(4*sizeof(float)));
    cgGLSetParameterPointer(rsx.mode,4,GL_FLOAT,sizeof(Epic12GpuVertex),(const void*)(8*sizeof(float)));
}
static bool rsx_buffer(unsigned index,unsigned bytes,GLenum usage) {
    glBindBuffer(GL_ARRAY_BUFFER,rsx.buf[index]);glBufferData(GL_ARRAY_BUFFER,bytes,NULL,usage);
    GLint size=0;glGetBufferParameteriv(GL_ARRAY_BUFFER,GL_BUFFER_SIZE,&size);return size==(int)bytes;
}
static bool rsx_init() {
    if(rsx.ready)return true;if(rsx.failed)return false;
    rsx.failed=true;
    rsx.cg=cgCreateContext();if(!rsx.cg)return false;
    rsx.vp=cgCreateProgram(rsx.cg,CG_BINARY,(const char*)epic12_rsx_vpo,CG_PROFILE_SCE_VP_RSX,NULL,NULL);
    rsx.fp=cgCreateProgram(rsx.cg,CG_BINARY,(const char*)epic12_rsx_exact_fpo,CG_PROFILE_SCE_FP_RSX,NULL,NULL);
    rsx.copy=cgCreateProgram(rsx.cg,CG_BINARY,(const char*)epic12_rsx_copy_fpo,CG_PROFILE_SCE_FP_RSX,NULL,NULL);
    if(!rsx.vp || !rsx.fp || !rsx.copy)return false;
    cgGLLoadProgram(rsx.vp);cgGLLoadProgram(rsx.fp);cgGLLoadProgram(rsx.copy);
#if EPIC12_RSX_ADD_FAST
    rsx.source=cgCreateProgram(rsx.cg,CG_BINARY,(const char*)epic12_rsx_source_fpo,CG_PROFILE_SCE_FP_RSX,NULL,NULL);
    if(!rsx.source)return false;cgGLLoadProgram(rsx.source);
#endif
    rsx.p=cgGetNamedParameter(rsx.vp,"p");rsx.uv=cgGetNamedParameter(rsx.vp,"uv");
    rsx.tint=cgGetNamedParameter(rsx.vp,"tint");rsx.mode=cgGetNamedParameter(rsx.vp,"mode");
    rsx.scale=cgGetNamedParameter(rsx.vp,"atlasScale");
    if(!rsx.p || !rsx.uv || !rsx.tint || !rsx.mode || !rsx.scale)return false;
    glGenBuffers(Epic12RsxExact::BUFFER_COUNT,rsx.buf);
    if(!rsx_buffer(Epic12RsxExact::SOURCE_PBO,128*128*4,GL_SYSTEM_DRAW_SCE) ||
       !rsx_buffer(Epic12RsxExact::DEST_PBO,512*512*4,GL_SYSTEM_DRAW_SCE) ||
       !rsx_buffer(Epic12RsxExact::READ_PBO,512*512*4,GL_SYSTEM_DRAW_SCE) ||
       !rsx_buffer(Epic12RsxExact::VERTS,Epic12RsxExact::MAX_VERTS*sizeof(Epic12GpuVertex),GL_SYSTEM_DRAW_SCE) ||
       !rsx_buffer(Epic12RsxExact::INDICES,Epic12RsxExact::MAX_RECTS*6*2,GL_SYSTEM_DRAW_SCE) ||
       !rsx_buffer(Epic12RsxExact::COPY_VERTS,4*sizeof(Epic12GpuVertex),GL_SYSTEM_DRAW_SCE) ||
       !rsx_buffer(Epic12RsxExact::ATLAS_STORAGE,2048*1024*4,GL_STATIC_DRAW) ||
       !rsx_buffer(Epic12RsxExact::TARGET_STORAGE,512*512*4,GL_STATIC_DRAW))return false;
    glBindBuffer(GL_ARRAY_BUFFER,rsx.buf[Epic12RsxExact::INDICES]);
    UINT16 *indices=(UINT16*)glMapBuffer(GL_ARRAY_BUFFER,GL_READ_WRITE);if(!indices)return false;
    for(unsigned i=0;i<Epic12RsxExact::MAX_RECTS;++i){unsigned b=i*4;UINT16 *v=indices+i*6;
        v[0]=b;v[1]=b+1;v[2]=b+2;v[3]=b+2;v[4]=b+1;v[5]=b+3;}
    glUnmapBuffer(GL_ARRAY_BUFFER);
    glBindBuffer(GL_ARRAY_BUFFER,rsx.buf[Epic12RsxExact::COPY_VERTS]);
    Epic12GpuVertex *quad=(Epic12GpuVertex*)glMapBuffer(GL_ARRAY_BUFFER,GL_READ_WRITE);if(!quad)return false;
    epic12_gpu_emit_quad(0,0,512,512,0,0,512,512,32,32,32,31,0,0,0,0,quad);glUnmapBuffer(GL_ARRAY_BUFFER);
    glGenTextures(4,rsx.tex);glActiveTexture(GL_TEXTURE0);
    for(unsigned i=0;i<4;++i){
        glBindTexture(GL_TEXTURE_2D,rsx.tex[i]);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        if(i<2){unsigned width=i==0?2048:512,height=i==0?1024:512;
            glBindBuffer(GL_TEXTURE_REFERENCE_BUFFER_SCE,rsx.buf[i==0?Epic12RsxExact::ATLAS_STORAGE:Epic12RsxExact::TARGET_STORAGE]);
            glTextureReferenceSCE(GL_TEXTURE_2D,1,width,height,1,GL_ARGB_SCE,width*4,0);
            glBindBuffer(GL_TEXTURE_REFERENCE_BUFFER_SCE,0);
        }
        else{unsigned size=i==2?512:128;glTexImage2D(GL_TEXTURE_2D,0,GL_ARGB_SCE,size,size,0,GL_BGRA,GL_UNSIGNED_INT_8_8_8_8_REV,NULL);}
    }
    glGenFramebuffersOES(2,rsx.fbo);
    for(unsigned i=0;i<2;++i){glBindFramebufferOES(GL_FRAMEBUFFER_OES,rsx.fbo[i]);
        glFramebufferTexture2DOES(GL_FRAMEBUFFER_OES,GL_COLOR_ATTACHMENT0_EXT,GL_TEXTURE_2D,rsx.tex[i],0);
        if(glCheckFramebufferStatusOES(GL_FRAMEBUFFER_OES)!=GL_FRAMEBUFFER_COMPLETE_OES)return false;}
    glDisable(GL_BLEND);glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glDisable(GL_SCISSOR_TEST);glDisable(GL_DITHER);
    glPixelStorei(GL_PACK_ALIGNMENT,4);glPixelStorei(GL_UNPACK_ALIGNMENT,4);
    cgGLEnableProfile(CG_PROFILE_SCE_VP_RSX);cgGLEnableProfile(CG_PROFILE_SCE_FP_RSX);cgGLBindProgram(rsx.vp);
    cgGLEnableClientState(rsx.p);cgGLEnableClientState(rsx.uv);cgGLEnableClientState(rsx.tint);cgGLEnableClientState(rsx.mode);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,rsx.buf[Epic12RsxExact::INDICES]);
    if(glGetError() || cgGetError())return false;
    rsx.cache.reset(128);rsx.ready=true;rsx.failed=false;
    ps3_mem_diag_print("[EPIC12 RSX EXACT] initialized atlas=2048x1024 linear_target=512x512 host_arena=4194304\n");return true;
}
static void rsx_copy(GLuint texture,GLuint fbo,int x,int y,int width,int height) {
    glBindFramebufferOES(GL_FRAMEBUFFER_OES,fbo);glViewport(x,y,width,height);
    glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,texture);cgGLBindProgram(rsx.copy);
    cgGLSetParameter4f(rsx.scale,1.f/512,1.f/512,0,0);rsx_arrays(rsx.buf[Epic12RsxExact::COPY_VERTS]);
    glDrawElements(GL_TRIANGLES,6,GL_UNSIGNED_SHORT,(const void*)0);
}
static bool rsx_source_page(int page,int slot) {
#if EPIC12_RSX_SOURCE_PROFILE
    RsxPhaseTimer phaseTimer;
#endif
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER_ARB,rsx.buf[Epic12RsxExact::SOURCE_PBO]);
    UINT32 *dst=(UINT32*)glMapBuffer(GL_PIXEL_UNPACK_BUFFER_ARB,GL_READ_WRITE);
    if(!dst)return false;
#if EPIC12_RSX_SOURCE_PROFILE
    RSX_PHASE(7);
#endif
    const int px=(page&63)*128,py=(page>>6)*128;
    for(unsigned y=0;y<128;++y){const UINT16 *s=epic12_get_read_row(py+y)+px;
        for(unsigned x=0;x<128;++x)dst[y*128+x]=epic12_in16_to_argb(s[x]);}
#if EPIC12_RSX_SOURCE_PROFILE
    RSX_PHASE(8);
#endif
    glUnmapBuffer(GL_PIXEL_UNPACK_BUFFER_ARB);
    glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,rsx.tex[Epic12RsxExact::PAGE]);
    glTexSubImage2D(GL_TEXTURE_2D,0,0,0,128,128,GL_BGRA,GL_UNSIGNED_INT_8_8_8_8_REV,NULL);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER_ARB,0);
#if EPIC12_RSX_SOURCE_PROFILE
    RSX_PHASE(9);
#endif
    rsx_copy(rsx.tex[Epic12RsxExact::PAGE],rsx.fbo[0],(slot&15)*128,(slot>>4)*128,128,128);
#if EPIC12_RSX_SOURCE_PROFILE
    RSX_PHASE(10);
    if(phaseTimer.active)++rsx_phase_pages;
#endif
    ++rsx.pages;return true;
}
static void rsx_mark(const char *stage,int index=0) {
#if EPIC12_RSX_PROFILE
    if(rsx.batches<4 || rsx.batches>=60 || (rsx.batches&31)==0)ps3_mem_diag_print("[EPIC12 RSX STAGE] batch=%llu stage=%s index=%d raw_commands=%u\n",rsx.batches,stage,index,g_epic12_blitter_commands);
#endif
}
static bool epic12_gpu_render(const Epic12GpuCommand *cmd,int count,const rectangle &bounds) {
    if(count<=0)return true;
#if EPIC12_RSX_PHASE_PROFILE
    RsxPhaseTimer phaseTimer;
#endif
    rsx_mark("context_enter");
    Epic12RsxScope scope;rsx_mark("context_ready");if(!scope.active){++rsx.no_context;return false;}
#if EPIC12_RSX_PROFILE
    const uint64_t begin=sys_time_get_system_time();
#endif
    if(!rsx_init()){++rsx.failures;return false;}
    rsx_mark("begin",count);
    const int width=bounds.max_x-bounds.min_x+1,height=bounds.max_y-bounds.min_y+1;
    if(width<=0 || height<=0 || width>512 || height>512 || count>4096){++rsx.failures;return false;}
    bool touched_rows[512]={false};
    for(int i=0;i<count;++i)for(int y=cmd[i].y-bounds.min_y;y<cmd[i].y-bounds.min_y+cmd[i].h;++y){
        if(y<0 || y>=height){++rsx.failures;return false;}touched_rows[y]=true;}
    for(int y=0;y<height;++y)if(touched_rows[y] && !epic12_get_write_row(bounds.min_y+y)){++rsx.failures;return false;}
    bool needed[EPIC12_VRAM_PAGES]={false};int slots[EPIC12_VRAM_PAGES];unsigned pages=0,vertices=0;
    for(int i=0;i<count;++i){rsx.offsets[i]=vertices;vertices+=epic12_gpu_vertex_count(cmd[i]);
        if(vertices>Epic12RsxExact::MAX_VERTS){++rsx.failures;return false;}
        for(int y=cmd[i].sy/128;y<=(cmd[i].sy+cmd[i].h-1)/128;++y)for(int x=cmd[i].sx/128;x<=(cmd[i].sx+cmd[i].w-1)/128;++x){
            int p=y*64+x;if(p<0 || p>=EPIC12_VRAM_PAGES){++rsx.failures;return false;}
            if(!needed[p]){needed[p]=true;if(++pages>128){++rsx.failures;return false;}}}}
    rsx.offsets[count]=vertices;rsx.cache.begin_batch(needed,slots);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,rsx.buf[Epic12RsxExact::INDICES]);
    cgGLBindProgram(rsx.vp);glDisable(GL_BLEND);
    RSX_PHASE(0);
    for(int p=0;p<EPIC12_VRAM_PAGES;++p)if(needed[p] && slots[p]<0){
        int slot=rsx.cache.allocate(p);if(slot<0 || !rsx_source_page(p,slot)){rsx.cache.clear();++rsx.failures;return false;}slots[p]=slot;}
    RSX_PHASE(1);
    rsx_mark("pages_uploaded",pages);
    glBindBuffer(GL_ARRAY_BUFFER,rsx.buf[Epic12RsxExact::VERTS]);
    Epic12GpuVertex *v=(Epic12GpuVertex*)glMapBuffer(GL_ARRAY_BUFFER,GL_READ_WRITE);
    if(!v){rsx.cache.clear();++rsx.failures;return false;}
    for(int i=0;i<count;++i)if(epic12_gpu_vertices(cmd[i],bounds,slots,v+rsx.offsets[i])!=(int)(rsx.offsets[i+1]-rsx.offsets[i])){
        glUnmapBuffer(GL_ARRAY_BUFFER);rsx.cache.clear();++rsx.failures;return false;}
    glUnmapBuffer(GL_ARRAY_BUFFER);rsx_mark("vertices_ready",vertices);
    RSX_PHASE(2);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER_ARB,rsx.buf[Epic12RsxExact::DEST_PBO]);
    UINT32 *bg=(UINT32*)glMapBuffer(GL_PIXEL_UNPACK_BUFFER_ARB,GL_READ_WRITE);if(!bg){++rsx.failures;return false;}
    for(int y=0;y<height;++y){const UINT16 *s=epic12_get_read_row(bounds.min_y+y)+bounds.min_x;
        for(int x=0;x<width;++x)bg[y*width+x]=epic12_in16_to_argb(s[x]);}
    glUnmapBuffer(GL_PIXEL_UNPACK_BUFFER_ARB);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,rsx.tex[Epic12RsxExact::SNAPSHOT]);
    glTexSubImage2D(GL_TEXTURE_2D,0,0,0,width,height,GL_BGRA,GL_UNSIGNED_INT_8_8_8_8_REV,NULL);glBindBuffer(GL_PIXEL_UNPACK_BUFFER_ARB,0);
    rsx_mark("background_uploaded");
    rsx_copy(rsx.tex[Epic12RsxExact::SNAPSHOT],rsx.fbo[1],0,0,512,512);rsx_mark("background_drawn");
    RSX_PHASE(3);
    glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,rsx.tex[Epic12RsxExact::ATLAS]);
    glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,rsx.tex[Epic12RsxExact::SNAPSHOT]);
    cgGLBindProgram(rsx.fp);cgGLSetParameter4f(rsx.scale,1.f/2048,1.f/1024,0,0);rsx_arrays(rsx.buf[Epic12RsxExact::VERTS]);
    int first=0,snapshot_end=0;rectangle snapshot;
    while(first<count){if(first==0)rsx_mark("groups_begin");int end=epic12_gpu_group_end(cmd,first,count,bounds,snapshot,true);
        if(epic12_gpu_feedback(cmd[first]) && first>=snapshot_end){
            snapshot_end=epic12_gpu_snapshot_end(cmd,first,end,count,bounds,snapshot,true);
            if(snapshot.min_x<0)snapshot.min_x=0;if(snapshot.min_y<0)snapshot.min_y=0;
            if(snapshot.max_x>=width)snapshot.max_x=width-1;if(snapshot.max_y>=height)snapshot.max_y=height-1;
            int w=snapshot.max_x-snapshot.min_x+1,h=snapshot.max_y-snapshot.min_y+1;
            if(w>0 && h>0){glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,rsx.tex[Epic12RsxExact::SNAPSHOT]);
                glCopyTexSubImage2D(GL_TEXTURE_2D,0,snapshot.min_x,snapshot.min_y,snapshot.min_x,snapshot.min_y,w,h);++rsx.snapshots;}}
#if EPIC12_RSX_ADD_FAST
        const bool additive=epic12_gpu_additive(cmd[first]);
        cgGLBindProgram((additive || !cmd[first].blend)?rsx.source:rsx.fp);
        if(additive){glEnable(GL_BLEND);glBlendEquation(GL_FUNC_ADD);glBlendFuncSeparate(GL_ONE,GL_ONE,GL_ONE,GL_ZERO);}
        else glDisable(GL_BLEND);
#endif
        unsigned start=rsx.offsets[first]/4,end_rect=rsx.offsets[end]/4;
        glDrawElements(GL_TRIANGLES,(end_rect-start)*6,GL_UNSIGNED_SHORT,(const void*)(uintptr_t)(start*6*2));++rsx.groups;first=end;
    }
    RSX_PHASE(4);
    rsx_mark("groups_submitted");

    glBindBuffer(GL_PIXEL_PACK_BUFFER_ARB,rsx.buf[Epic12RsxExact::READ_PBO]);
    // PSGL's fast PBO path sets destination pitch to read width * 4 and
    // uses cellGcmSetTransferImage. Keep that pitch aligned to 64 bytes.
    const int read_width=(width+15)&~15;
#if EPIC12_RSX_PROFILE
    if(rsx.batches>=60)ps3_mem_diag_print("[EPIC12 RSX READ] batch=%llu width=%d height=%d read_width=%d pitch=%d\n",rsx.batches,width,height,read_width,read_width*4);
#endif
    glReadPixels(0,0,read_width,height,GL_BGRA,GL_UNSIGNED_INT_8_8_8_8_REV,NULL);
    rsx_mark("readpixels_returned");
    const UINT32 *result=(const UINT32*)glMapBuffer(GL_PIXEL_PACK_BUFFER_ARB,GL_READ_ONLY);
    if(!result){rsx.cache.clear();++rsx.failures;return false;}
    RSX_PHASE(5);
    rsx_mark("readback_mapped");
#if EPIC12_RSX_PROFILE
    rsx.elapsed_us+=sys_time_get_system_time()-begin;
#endif
#if EPIC12_RSX_SHADOW
    const UINT64 delay=epic12_device_blit_delay;
    for(int i=0;i<count;++i)epic12_gpu_replay(cmd[i]);
    epic12_device_blit_delay=delay;rsx_mark("cpu_reference_done");
#endif
    for(int y=0;y<height;++y){
#if EPIC12_RSX_SHADOW
        const UINT16 *dst=epic12_get_read_row(bounds.min_y+y)+bounds.min_x;
#else
        if(!touched_rows[y])continue;
        UINT16 *dst=epic12_get_write_row(bounds.min_y+y)+bounds.min_x;
#endif
        for(int x=0;x<width;++x){UINT16 pixel=epic12_argb_to_in16(result[y*read_width+x]);
#if EPIC12_RSX_SHADOW
            ++rsx.shadow_pixels;if(pixel!=dst[x]){if(rsx.shadow_mismatch<4)ps3_mem_diag_print("[EPIC12 RSX EXACT] mismatch batch=%llu x=%d y=%d gpu=%04x cpu=%04x\n",rsx.batches,bounds.min_x+x,bounds.min_y+y,pixel,dst[x]);++rsx.shadow_mismatch;}
#else
            dst[x]=pixel;
#endif
        }}
    glUnmapBuffer(GL_PIXEL_PACK_BUFFER_ARB);glBindBuffer(GL_PIXEL_PACK_BUFFER_ARB,0);
    RSX_PHASE(6);
#if EPIC12_RSX_PHASE_PROFILE
    if(phaseTimer.active)++rsx_phase_batches;
#endif
    rsx_mark("compared");++rsx.batches;rsx.pixels+=(unsigned)width*height;return true;
}
static inline void epic12_ps3_gpu_invalidate(const rectangle &r){if(rsx.ready)rsx.cache.invalidate(r.min_x,r.min_y,r.max_x,r.max_y);}
static inline void epic12_ps3_gpu_reset(){if(rsx.ready)rsx.cache.clear();}
#if EPIC12_RSX_WAIT_PROFILE
extern "C" unsigned long long epic12_wait_calls,epic12_wait_us,epic12_wait_max_us;
#endif
static void epic12_rsx_diag(){
#if EPIC12_RSX_WAIT_PROFILE
    ps3_mem_diag_print("[EPIC12 RSX WAIT] calls=%llu wait_us=%llu max_us=%llu\n",epic12_wait_calls,epic12_wait_us,epic12_wait_max_us);
#endif
#if EPIC12_RSX_SOURCE_PROFILE
    ps3_mem_diag_print("[EPIC12 RSX SOURCE] pages=%llu map_us=%llu convert_us=%llu upload_us=%llu copy_us=%llu\n",rsx_phase_pages,rsx_phase_us[7],rsx_phase_us[8],rsx_phase_us[9],rsx_phase_us[10]);
#endif
#if EPIC12_RSX_PHASE_PROFILE
    ps3_mem_diag_print("[EPIC12 RSX PHASE] frames=%u batches=%llu setup_us=%llu pages_us=%llu vertices_us=%llu background_us=%llu submit_us=%llu readwait_us=%llu convert_us=%llu\n",epic12_rsx_phase_frames,rsx_phase_batches,rsx_phase_us[0],rsx_phase_us[1],rsx_phase_us[2],rsx_phase_us[3],rsx_phase_us[4],rsx_phase_us[5],rsx_phase_us[6]);
#endif
ps3_mem_diag_print("[EPIC12 RSX EXACT] batches=%llu groups=%llu snapshots=%llu source_pages=%llu readback_pixels=%llu failures=%llu no_context=%llu shadow_pixels=%llu shadow_mismatch=%llu gpu_path_us=%llu\n",rsx.batches,rsx.groups,rsx.snapshots,rsx.pages,rsx.pixels,rsx.failures,rsx.no_context,rsx.shadow_pixels,rsx.shadow_mismatch,rsx.elapsed_us);}
static void epic12_ps3_gpu_exit(){
    {Epic12RsxScope scope;if(!scope.active)return;glFinish();if(rsx.cg)cgDestroyContext(rsx.cg);
     glDeleteFramebuffersOES(2,rsx.fbo);glDeleteTextures(4,rsx.tex);glDeleteBuffers(Epic12RsxExact::BUFFER_COUNT,rsx.buf);}
    if(rsx.context)psglDestroyContext(rsx.context);rsx.context=NULL;rsx.device=NULL;rsx.ready=false;
}
#endif
