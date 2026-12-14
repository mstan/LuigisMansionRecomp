/* SPDX-License-Identifier: MIT */
#include "backend/native_function_abi.h"
#include "backend/native_function_fp.h"
#include "gcnllr/native_ui_view.h"
#include <math.h>

#define WORD(addr) dr_native_memory_read(cpu,mem,(addr),4,true,cpu->work)
#define SET(addr,value) dr_native_memory_write(cpu,mem,(addr),4,(value),true,cpu->work)
#define FLOAT(addr) dr_native_float32(WORD(addr))
#define BYTE(addr) dr_native_memory_read(cpu,mem,(addr),1,true,cpu->work)
#define ROOM_VIEWS 0x803a4c80u

static float expansion(void) {
    float scale=dr_native_ui_view_pixel_aspect(640,480);
    return scale>0.f ? scale : 1.f;
}

/* Match the bounds used by the game's room lookup (80017ec0). For the
 * normal side-on lens the widest visible ray hits the near wall at the
 * bottom of the picture. Keep that ray inside the wall as Luigi moves.
 * The view can cover a pair of connected rooms, e.g. the stair landing. */
static float room_view(DrNativeCpu *cpu,u8 *mem,float scale,float *center) {
    if (scale<=1.f || WORD(0x804d80a0)!=2 || WORD(0x804d80a4)!=2 ||
        WORD(0x804d80c4) || WORD(0x804d8088)) return scale;
    const u32 view=WORD(ROOM_VIEWS);
    if (!view || !dr_native_mem1(cpu,view,0xe0)) return scale;
    const float eye=FLOAT(view+0x98), z=FLOAT(view+0xa0);
    const float dy=FLOAT(view+0x9c)-FLOAT(view+0x90);
    const float dz=z-FLOAT(view+0x94), fov=FLOAT(view+0xac);
    if (eye!=FLOAT(view+0x8c) || dz<=0 || dy<0 ||
        fabsf(fov-26.f)>0.01f) return scale;
    const u32 table=WORD(0x804d8170), count=BYTE(0x804d8220);
    if (!table || !count || count>64) return scale;
    float left=INFINITY, right=-INFINITY, front=-INFINITY;
    for (u32 i=0;i<count;i++) {
        const u32 id=BYTE(0x803a49b0+i);
        const u32 row=table+id*0x30u;
        if (id==255 || !dr_native_mem1(cpu,row,0x30)) return scale;
        left=fminf(left,(float)(int32_t)WORD(row+8));
        right=fmaxf(right,(float)(int32_t)WORD(row+0x14));
        front=fmaxf(front,(float)(int32_t)WORD(row+0x1c));
    }
    if (left>=right || eye<left || eye>right || z<=front) return scale;
    const float slope=tanf(fov*0.00872664626f);
    /* Room limits describe the collision box. Allow for the thickness
     * of the visible trim just behind its front plane. */
    const float half=(z-front)*hypotf(dz,dy)*slope*(4.f/3.f)*1.05f/(dz-slope*dy);
    if (!(half>0.f)) return scale;
    const float fit=fmaxf(1.f,(right-left)/(2.f*half));
    if (center) {
        const float limit=fmaxf(0.f,(right-left)*0.5f-half*scale);
        const float mid=(left+right)*0.5f;
        /* Ease into the limit over a short distance, with continuous slope. */
        const float ease=fminf(limit,half*0.16f);
        float d=fabsf(eye-mid);
        if (d>=limit+ease) d=limit;
        else if (d>limit-ease) {
            const float remaining=limit+ease-d;
            d=limit-remaining*remaining/(4.f*ease);
        }
        *center=mid+copysignf(d,eye-mid);
    }
    return fminf(scale,fit);
}

void lm_frame_room(DrNativeCpu *cpu,u8 *mem,u32 *saved) {
    const float scale=expansion();
    saved[0]=UINT32_MAX-1;
    if (scale<=1.f) return;
    const u32 view=WORD(ROOM_VIEWS);
    if (!view || !dr_native_mem1(cpu,view,0xe0)) return;
    float x=FLOAT(view+0x98);
    const float fit=room_view(cpu,mem,scale,&x);
    /* For narrow rooms the common view transform limits the scissor.
     * The reduced projection below cancels its scaling in the interior. */
    if (fit==scale && x==FLOAT(view+0x98)) return;
    saved[0]=fit<scale ? dr_native_ui_view_begin(cpu,scale/fit,0.f) : UINT32_MAX;
    /* 800115f8 reloads the selected view via 80020790 before each pass.
     * Move the source eye and target together so the game rebuilds the
     * matrix, its J3D copy and the culling planes from the same origin.
     * View 2 follows view 0 for the inset lighting pass only when aligned. */
    saved[1]=view;
    saved[2]=WORD(view+0x98);
    saved[3]=0;
    const u32 light=WORD(ROOM_VIEWS+8);
    if (light && light!=view && dr_native_mem1(cpu,light,0xe0) &&
        WORD(light+0x98)==saved[2] && WORD(light+0x8c)==saved[2] &&
        WORD(light+0xa0)==WORD(view+0xa0) && WORD(light+0xac)==WORD(view+0xac)) {
        saved[3]=light;
        SET(light+0x98,dr_native_float32_bits(x));
        SET(light+0x8c,dr_native_float32_bits(x));
    }
    SET(view+0x98,dr_native_float32_bits(x));
    SET(view+0x8c,dr_native_float32_bits(x));
}

void lm_restore_room(DrNativeCpu *cpu,u8 *mem,const u32 *saved) {
    if (saved[0]==UINT32_MAX-1) return;
    SET(saved[1]+0x98,saved[2]);
    SET(saved[1]+0x8c,saved[2]);
    if (saved[3]) {
        SET(saved[3]+0x98,saved[2]);
        SET(saved[3]+0x8c,saved[2]);
    }
    dr_native_ui_view_end(cpu,saved[0]);
}

/* Both views build their projection and culling planes from this field.
 * Restore the caller's value so repeated shadow and mirror passes never
 * compound the expansion, even in one frame. */
u32 lm_projection(DrNativeCpu *cpu,u8 *mem,u32 camera) {
    const float scale=expansion();
    if (scale==1.f) return 0;
    /* The map and inventory render inside the device's centered UI scope.
     * Its transform already adjusts the camera, marker and clipping together. */
    const u32 modal=WORD(0x804d80c4);
    if (modal==2 || modal==3) return 0;
    /* Only the professor's camera follows the right-hand bezel. The room
     * also uses 638x478 and 140x200 passes that need a wider projection.
     * A positive aspect has a clear sign bit, leaving it free for this pair
     * of original 16-bit viewport coordinates. */
    const u32 x=WORD(camera+0x1ec), width=WORD(camera+0x1f4);
    if (width && width<=128 && x>=320 && x<640) {
        const float adjusted=640.f+((float)x-640.f)/scale;
        if (adjusted<0 || adjusted>=640.f || width/scale<1.f) return 0;
        SET(camera+0x1ec,(u32)(adjusted+.5f));
        SET(camera+0x1f4,(u32)(width/scale+.5f));
        return 0x80000000u|(x<<16)|width;
    }
    const u32 original=WORD(camera+0x94);
    if (!original) return 0;
    const float aspect=dr_native_float32(original)*room_view(cpu,mem,scale,NULL);
    SET(camera+0x94,dr_native_float32_bits(aspect));
    return original;
}

void lm_restore(DrNativeCpu *cpu,u8 *mem,u32 camera,u32 original) {
    if (original & 0x80000000u) {
        SET(camera+0x1ec,(original>>16)&0x7fff);
        SET(camera+0x1f4,original&0xffff);
    } else if (original) SET(camera+0x94,original);
}

void lm_frustum(DrNativeCpu *cpu,u8 *mem) {
    const float scale=expansion();
    if (scale==1.f) return;
    const u32 modal=WORD(0x804d80c4);
    if (modal==2 || modal==3) return;
    const double delta=(cpu->fpr[4].lane[0]-cpu->fpr[3].lane[0])*(scale-1.)*.5;
    cpu->fpr[3].lane[0]-=delta;
    cpu->fpr[4].lane[0]+=delta;
}

u32 lm_ui(DrNativeCpu *cpu,u8 *mem,u32 kind) {
    const float scale=expansion();
    if (scale==1.f) return UINT32_MAX;
    /* The money screen is nested in the device housing. Keep its local
     * offsets (including the slide-in) relative to the same right edge.
     * Direct child pictures inherit their enclosing pass unchanged. */
    if (kind==7 && (cpu->lr==0x8003bedc || cpu->lr==0x8003bf20))
        return UINT32_MAX;
    /* The room banner draws two pictures with independent fades. Only
     * these two calls override the surrounding UI's horizontal anchor. */
    if (kind==5) {
        if (cpu->lr==0x80045c38) return dr_native_ui_view_begin(cpu,scale,-1.f);
        if (cpu->lr==0x80045c70) return dr_native_ui_view_begin(cpu,scale,1.f);
        return UINT32_MAX;
    }
    const u32 room=WORD(0x804d80a4);
    float anchor=0.f;
    if (WORD(0x804d80a0)==2 && (room==2 || room==3) && !WORD(0x804d80c4)) {
        if (kind==1 || (kind==6 && cpu->lr==0x8005706c)) anchor=1.f;
        if (kind==2) anchor=-1.f;
    }
    return dr_native_ui_view_begin(cpu,scale,anchor);
}
