/* SPDX-License-Identifier: MIT */
#include "backend/native_function_abi.h"
#include "backend/native_function_fp.h"
#include "gcnllr/native_gx.h"
#include <math.h>

extern bool gcn_native_keyboard_mouse(DrNativeCpu*, u32, u32, GcnllrKeyboardMouseInput*);

#define WORD(addr) dr_native_memory_read(cpu,mem,(addr),4,true,cpu->work)
#define BYTE(addr) dr_native_memory_read(cpu,mem,(addr),1,true,cpu->work)
#define FLOAT(addr) dr_native_float32(WORD(addr))
#define PUT(addr,bits) dr_native_memory_write(cpu,mem,(addr),4,(bits),true,cpu->work)

/* Only the active pad can acquire the cursor. Scripted actors, menus and
 * scene changes return control to the game and discard pending deltas. */
static bool relative(DrNativeCpu *cpu,u8 *mem,u32 player,u32 take,GcnllrKeyboardMouseInput *input) {
    if (!player || !dr_native_mem1(cpu,player+0x1143,1)) return false;
    const u32 pad=WORD(0x804d8078), controller=WORD(player+0x7d4);
    const u32 room=WORD(0x804d80a4);
    const bool active=pad && dr_native_mem1(cpu,controller,0x1b4) && WORD(controller+0x1b0)==pad &&
        WORD(0x804d80a0)==2 && (room==2 || room==3) &&
        !WORD(0x804d80c4) && !WORD(0x804d8088) && !BYTE(player+0x1143);
    return gcn_native_keyboard_mouse(cpu,0,active ? take :
        GCNLLR_MOUSE_NO_ACTIVATE | GCNLLR_MOUSE_TAKE_AIM,input) && active;
}

/* The pose controller runs before the facing controller. Read the same
 * motion sample twice and consume it only once, when updating heading. */
void lm_elevation(DrNativeCpu *cpu,u8 *mem) {
    if (cpu->lr!=0x800b616c) return;
    /* Caller keeps Luigi in r30. The native ABI stores r14..31 separately. */
    const u32 player=cpu->nonvolatile_gpr[30-14], pose=cpu->gpr[3], args=cpu->gpr[5];
    if (!player || !dr_native_mem1(cpu,player,0x7f0) || WORD(player+0x7ec)!=pose) return;
    GcnllrKeyboardMouseInput input;
    if (!relative(cpu,mem,player,0,&input) || !input.lock_on || !input.pitch ||
        WORD(args+4)>3 || WORD(pose+0x370)>3 || BYTE(player+0x1142)) return;
    /* Normalized elevation belongs to Luigi's flashlight/Poltergust rig.
     * Preserve the game's animation limits and automatic targeting. */
    const float height=FLOAT(pose+0x240)+input.pitch*1.8f;
    PUT(pose+0x240,dr_native_float32_bits(fmaxf(0.f,fminf(1.f,height))));
}

void lm_heading(DrNativeCpu *cpu,u8 *mem) {
    if (cpu->lr!=0x800b6f94) return;
    const u32 q=cpu->gpr[4], player=q-0xf38, args=cpu->gpr[6], target=cpu->gpr[3];
    GcnllrKeyboardMouseInput input;
    if (!relative(cpu,mem,player,GCNLLR_MOUSE_TAKE_AIM,&input)) return;
    /* During a tether the game owns the nozzle and body together. Keep
     * consuming relative motion so it cannot jump on release. */
    const u32 pose=WORD(player+0x7ec);
    if (!pose || WORD(pose+0x370)>3 || WORD(args+0x14)>3 || BYTE(player+0x1142)) return;
    /* Keep the game-computed camera-relative walk vector and ghost tug.
     * Suppress only the walk-to-turn coupling for this facing update. */
    dr_native_memory_write(cpu,mem,args+0x38,1,0,true,cpu->work);
    /* Set the game's desired bearing. Let its own facing controller turn
     * the body and beam together, including after the flick ends. */
    float dx=-input.yaw, up=input.pitch;
    const float threshold=0.00785f;
    if (input.lock_on) {
        /* Freeze the current heading even partway through a turn. */
        for (u32 i=0;i<4;i++) PUT(target+4*i,WORD(q+4*i));
    } else if (dx*dx+up*up>=threshold*threshold) {
        if (fabsf(dx)<0.16f*fabsf(up)) dx=0.f;
        if (fabsf(up)<0.16f*fabsf(dx)) up=0.f;
        /* gCamera._54 is the screen-right vector. Luigi's local
         * forward axis is +Z and positive heading turns toward -X. */
        const float rx=FLOAT(0x803a3820+0x54), rz=FLOAT(0x803a3820+0x5c);
        if (rx*rx+rz*rz>0.01f) {
            const float half=0.5f*atan2f(-(dx*rx+up*rz),dx*rz-up*rx);
            PUT(target,0);
            PUT(target+4,dr_native_float32_bits(sinf(half)));
            PUT(target+8,0);
            PUT(target+12,dr_native_float32_bits(cosf(half)));
        }
    }
    /* The original controller blends along the short arc at 30 Hz.
     * Limit a reversal to about 33 degrees on its first update, then
     * ease out by taking just over half of the remaining small angle.
     * Finish below two degrees to avoid an endless tail. */
    const float dot=fabsf(FLOAT(q+4)*FLOAT(target+4)+FLOAT(q+12)*FLOAT(target+12));
    const float blend=dot>0.99985f ? 1.f : fminf(0.54f,0.23f/sqrtf(1.f-dot*dot));
    PUT(args,dr_native_float32_bits(blend));
    PUT(target+0x10,0);
}
