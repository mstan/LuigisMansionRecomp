# SPDX-License-Identifier: MIT
"""GLME01 revision 0. Addresses refer to the original DOL."""
from native_hook_codegen import wrap_bodies


def after_dol(output, profile, options):
    def call(name):
        return (f"    extern void {name}(DrNativeCpu*,u8*);\n    {name}(cpu,mem);", "")

    camera = ("""    extern u32 lm_projection(DrNativeCpu*,u8*,u32);
    extern void lm_restore(DrNativeCpu*,u8*,u32,u32);
    const u32 camera=cpu->gpr[3], aspect=lm_projection(cpu,mem,camera);""",
              "lm_restore(cpu,mem,camera,aspect);")
    hooks = {
        # Limit the change to the main room draw. The simulation and
        # scripted views retain the camera selected by the game.
        "0x8000BCE8": ("""    extern void lm_frame_room(DrNativeCpu*,u8*,u32*);
    extern void lm_restore_room(DrNativeCpu*,u8*,const u32*);
    u32 saved_view[4]={0};
    lm_frame_room(cpu,mem,saved_view);""", "lm_restore_room(cpu,mem,saved_view);"),
        "0x80008654": camera,
        "0x800087D0": camera,
        "0x80008928": call("lm_frustum"),
        "0x80078D14": call("lm_heading"),
        "0x8007D438": call("lm_elevation"),
    }
    # Frame each complete pass, including custom geometry, glyphs and
    # scissoring. The transition compositor runs outside these scopes.
    for address, kind in (
        ("0x8000C598", 0),  # entire Game Boy Horror map, including 3D and scissor
        ("0x8000CAA0", 0),  # inventory
        ("0x8003E7B0", 0),  # interface and dialogue
        ("0x800433B4", 0),  # Game Boy Horror
        ("0x800458D0", 0),
        ("0x8003D634", 1),  # device housing and contents
        ("0x800417F8", 2),  # heart and health digits
        ("0x80050D98", 3),
        ("0x80046120", 4),
        ("0x8003BF94", 5),  # room and floor use distinct calls to this picture draw
        ("0x801B1ABC", 6),  # standalone J2D screens
        ("0x801B47E4", 7),  # standalone pictures
    ):
        hooks[address] = (f"""    extern u32 lm_ui(DrNativeCpu*,u8*,u32);
    extern void dr_native_ui_view_end(DrNativeCpu*,u32);
    const u32 token=lm_ui(cpu,mem,{kind});""", "dr_native_ui_view_end(cpu,token);")
    wrap_bodies(output, hooks)
