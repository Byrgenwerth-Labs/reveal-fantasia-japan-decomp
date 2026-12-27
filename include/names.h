// names.h -- names of ours for numbers and expressions that several files use, each group with what it rests on

#ifndef HH_NAMES_H
#define HH_NAMES_H

// The menus: the index of each one's entry in MENUROOT.ml. The ..._create() of the file in the comment takes this entry for its own, and MENU_create() puts its
// ..._dispat() there. Entry 0 stands for the game itself, without a menu; 44 and 45 are empty
#define ML_HAPBAR 1                                        // hapbar.c
#define ML_R12BAR_R1 2                                     // r12bar.c, R12BAR_dispat_r1()
#define ML_R12BAR_R2 3                                     // r12bar.c, R12BAR_dispat_r2()
#define ML_SWIN_CREDIT 4                                   // swin.c, SWIN_dispat_credit()
#define ML_SWIN_NFAIRY 5                                   // swin.c, SWIN_dispat_nfairy()
#define ML_DARKNESS 6                                      // darkness.c
#define ML_SELL0 7                                         // sell0.c
#define ML_SELL1 8                                         // sell1.c
#define ML_SELL2 9                                         // sell2.c
#define ML_SELL3 10                                        // sell3.c
#define ML_MATMIX0 11                                      // matmix0.c
#define ML_MATMIX1 12                                      // matmix1.c
#define ML_REPAY 13                                        // repay.c
#define ML_MIRACLEI 14                                     // miraclei.c
#define ML_MIRACLES 15                                     // miracles.c
#define ML_TRFAIRY 16                                      // trfairy.c
#define ML_TRMANUAL 17                                     // trmanual.c
#define ML_TRBOOK 18                                       // trbook.c
#define ML_MOVIE 19                                        // movie.c
#define ML_PICTURE 20                                      // picture.c
#define ML_MIXCARD 21                                      // mixcard.c
#define ML_DBGMENU 22                                      // dbgmenu.c
#define ML_MIXRES 23                                       // mixres.c
#define ML_SMOKE 24                                        // smoke.c
#define ML_BOOKC 25                                        // bookc.c
#define ML_CAPTION 26                                      // caption.c
#define ML_BOOK 27                                         // book.c
#define ML_NAMEENT 28                                      // nameent.c
#define ML_FILER 29                                        // filer.c
#define ML_OPTIONAL 30                                     // optional.c
#define ML_PROLOGUE 31                                     // prologue.c
#define ML_TITMENU 32                                      // titmenu.c
#define ML_TOPMENU 33                                      // topmenu.c
#define ML_SELFAIRY 34                                     // selfairy.c
#define ML_EQFAIRY 35                                      // eqfairy.c
#define ML_MATWIN1 36                                      // matwin1.c
#define ML_MATWIN2 37                                      // matwin2.c
#define ML_EXTMENU 38                                      // extmenu.c
#define ML_SPULEV 39                                       // spulev.c
#define ML_SNDTEST 40                                      // sndtest.c
#define ML_FADETEST 41                                     // fadetest.c
#define ML_EVITEM 42                                       // evitem.c
#define ML_BKFAIRY 43                                      // bkfairy.c
#define ML_BKMANUAL 46                                     // bkmanual.c
#define ML_WORLDMAP 47                                     // worldmap.c
#define ML_WMAPMAN 48                                      // wmapman.c
#define ML_RANDMAT 49                                      // randmat.c
#define ML_RETMENU 50                                      // retmenu.c
#define ML_MOVTEST 51                                      // movtest.c
#define ML_ILLUST 52                                       // illust.c
#define ML_GOLDCRNS 53                                     // goldcrns.c
#define ML_DUNMAPS 54                                      // dunmaps.c
#define ML_DUNMAPL 55                                      // dunmapl.c
#define ML_COMSWIN 56                                      // comswin.c
#define ML_NAMEPLT 57                                      // nameplt.c
#define ML_STATWIN 58                                      // statwin.c
#define ML_STFROL 59                                       // stfrol.c

// MENULIST.cmd: what the ..._dispat() of a menu is to do. Read from these functions, which all have the same five cases
#define MLC_CREATE 1
#define MLC_CLOSE 2                                        // it fades out and then ends itself
#define MLC_KILL 3
#define MLC_HIDE 4
#define MLC_SHOW 5                                         // creates it if it isn't there

// MENULIST.f: the members of the entry that somebody has set; _position() of each menu fills in the others. MENU_updfld_ml() takes the same bits
#define MLF_X 0x001
#define MLF_Y 0x002
#define MLF_Z 0x004
#define MLF_W 0x008
#define MLF_H 0x010
#define MLF_R 0x020
#define MLF_G 0x040
#define MLF_B 0x080
#define MLF_A 0x100
#define MLF_ALL 0x3FF

// MENU.f: MENU_updfld_a() fades a menu out that has it
#define MENUF_HIDDEN 0x0001

// The textures of a menu, as MENU_loadtex() and MENU_loadtex1() leave them in texd: their number, then a pointer to each. So the first one is n = 1
#define MENU_TEXTURE(menu, n) (((void **) ((MENU *) (menu))->texd)[n])

// The smaller and the larger of two values. The original must have had such macros: wherever one limit stands inside another, the inner one is worked out twice. Of the
// four ways to write the pair only this one gives the original's instructions
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) < (b) ? (b) : (a))

// The flags of the game, the bits of GAMECNF.f, by their number. The records have it as UINT32 f[256], but the instructions take the byte n >> 3 and in it the bit
// n & 7, wherever a flag is tested, set or cleared, with a constant number as well as with a calculated one
#define GCNF_FLAG(cnf, n) ((((UINT8 *) (cnf)->f)[(n) >> 3] & (1 << ((n) & 7))) != 0)
#define GCNF_SETFLAG(cnf, n) (((UINT8 *) (cnf)->f)[(n) >> 3] |= 1 << ((n) & 7))
#define GCNF_CLRFLAG(cnf, n) (((UINT8 *) (cnf)->f)[(n) >> 3] &= ~(1 << ((n) & 7)))

// The repeat counters of a stick, INT32 stick[12] in many menus, as PAD_dir_a2d() leaves them: the upper half counts the steps that are due, the lower half the way
// to the next one. The records have whole numbers, but the instructions read and clear the upper half alone
#define STICK_STEPS(n) (((UINT16 *) &(n))[1])

// The colour of a MISCFLD as one number, as GRBAT_set_txs() takes it: r is the lowest byte, a the highest
#define FLD_RGBA(fld) (*(UINT32 *) &(fld).r)

// The shapes for GRBAT_set_f() and its relatives, the low byte of GRBC.mode. Each comment names the function of grbatch.c that builds the shape, with the kind that
// it gives the GS in PRIM and the number of vertices
#define GRB_LINE 1                                         // _line_dma: a line, 2 vertices
#define GRB_RECT 2                                         // _rect_dma: a strip of 4, from 2 vertices that are opposite corners
#define GRB_TRI 3                                          // _pol3_dma: a triangle, 3 vertices
#define GRB_QUAD 4                                         // _pol4_dma: a strip, 4 vertices
#define GRB_STRIP6 6                                       // _str6_g_dma: a strip, 6 vertices, each with a colour
#define GRB_FAN9 9                                         // _fan9_g_dma: a fan, the centre and 8 vertices around it, each with a colour; the last triangle closes it
#define GRB_FAN 13                                         // _fanx_f_dma: a fan, as many vertices as GRBAT_setv_f() and its relatives are told

// Object.h.type: what an object is, and so what its pUser points to. OBJ_update() calls fn_obj_update[type]; the comments name that function, or for a type that has
// none the function that sets it. OBJ_render() has three more. 6 isn't known
#define OBJT_NULL 0                                         // x_create_null_object: a place without a model
#define OBJT_CELL 1                                         // Cell
#define OBJT_CAMERA 2                                       // fn_camera_update
#define OBJT_LIGHT 3                                        // fn_light_update
#define OBJT_STATIC 4                                       // render_static_object: an ordinary object of the map
#define OBJT_ACTOR 5                                        // fn_actor_update: Actor
#define OBJT_EMITTER 7                                      // OBJ_create_particle_object: PARTICLEEMITTER
#define OBJT_EFFECTOR 8                                     // EffectorUpdate: Effector
#define OBJT_BILLBOARD 9                                    // init_billboard_group
#define OBJT_CLOTH 10                                       // CLOTH_update
#define OBJT_CHECKER 11                                     // fn_checker_update
#define OBJT_SFX 12                                         // SND_updobjsfx
#define OBJT_VOX 13                                         // SND_updobjvox
#define OBJT_THING 14                                       // OBJ_thing_update: Thing, an object that the player can move
#define OBJT_FLARE 15                                       // OBJ_flare_update
#define OBJT_WATER 16                                       // OBJ_water_update
#define OBJT_FLOOR 17                                       // OBJ_to_floor
#define OBJT_TERRAIN 18                                     // RenderTerrain
#define OBJT_JEWEL 19                                       // OBJ_jewel_update
#define OBJT_SHOOT 20                                       // OBJ_shoot_update
#define OBJT_CONTAINER 21                                   // CONTAINER_render: a cell whose objects move with it
#define OBJT_SHADOW 22                                      // RenderList_add_shadow: the one header for all shadows in the drawing list
#define OBJT_FREE 255                                       // OBJ_free

// Camera.mode: CAM_update() calls CAM_update_func[mode], whose names these are
#define CAMM_NONE 0
#define CAMM_FOLLOW_PC 1
#define CAMM_LOOK_AT 2
#define CAMM_INTERPOLATE 3
#define CAMM_FIRST_PERSON 4
#define CAMM_GOTO_BEHIND 5
#define CAMM_FIX_LOOKAT 6
#define CAMM_FIX_LOOKAT_TO 7
#define CAMM_FLY_THROUGH 8

// Effector.i_flag: what the calculations of effector.c do with a bit
#define EFFF_AMBIENT 0x0100                                 // EFF_color() changes the scene's ambient light
#define EFFF_MATERIAL 0x0200                                // pTarget is a MATERIAL
#define EFFF_FINISHED 0x2000                                // t_value() has reached the end; x_effector_is_finished() asks for it
#define EFFF_LIGHT 0x4000                                   // pTarget is a LIGHT
#define EFFF_REPEAT 0x8000                                  // it goes there and back again without an end

// SCRIPT_TRACK.flag: what a script waits for. SCR_update() clears the bit when it is over and goes on only when none is left
#define SCRF_YESNO 0x04                                     // an answer to x_askyn()
#define SCRF_SELECT 0x08                                    // a choice in x_select()
#define SCRF_WINDOW 0x10                                    // the dialogue window
#define SCRF_MOVE 0x20                                      // an object that is on its way
#define SCRF_TIME 0x40                                      // a number of screen refreshes
#define SCRF_EXIT 0x80                                      // nothing: the script ends

// SCRIPT_TRACK.state: why the player is locked while the script runs
#define SCRS_EVENT 0x40                                     // x_start_event(), or a line of dialogue
#define SCRS_WINDOW 0x80                                    // a window

#endif
