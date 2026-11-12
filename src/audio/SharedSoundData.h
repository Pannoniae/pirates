// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
// 129f10, 129f60, 12a060 are AudioSystem::FindSoundType / FindSoundId / FindLoadType, 12c150 the out-of-line
// VolumeChannel::Chain (audio/AudioSystem.h).
#ifndef AUDIO_SHAREDSOUNDDATA_H
#define AUDIO_SHAREDSOUNDDATA_H

#include <vector>

#include "audio/Sound.h"
#include "game/GameTypes.h"

// A set of sounds played and faded together (AudioSystem::PlaySoundGroup, the audio commands 0x22, 0x23, 0x2c).
// Only what the audio queue uses is declared; the rest of the object is not read.
class SoundGroup {
public:
    // Stops every sound at once.
    void StopAll();
    void FadeOut(float time);
    void SetVolume(float volume);

    std::vector<Sound*> m_sounds;
    unsigned char m_unk10[0x22];
    bool m_unk32;  // the commands leave the group alone while it is clear
};

int FUN_00529d60(char* Str1);  // __stdcall
int FUN_00529ec0(char* Str1);  // __stdcall
int FUN_00529fb0(char* Str1);  // __stdcall
char FUN_0052a000();
char FUN_0052a0c0();
char FUN_0052a140();
char FUN_0052a1b0();
char FUN_0052a220();
char FUN_0052a280();
char FUN_0052a2e0();
char FUN_0052a340();
char FUN_0052a460();
char FUN_0052a490();
char FUN_0052a4c0();
char FUN_0052a520();
char FUN_0052a550();
char FUN_0052a5a0();
char FUN_0052a5f0();
char FUN_0052a640();
char FUN_0052a690();
char FUN_0052a6e0();
char FUN_0052a720();
// undefined Catch@0052a7e5()  (a member function or a name that is not a C++ identifier: declare it properly)
char FUN_0052a800();
// void __thiscall ?_Xlen@?$vector@Ubase_desc@class_base@detail@luabind@@V?$allocator@Ubase_desc@class_base@detail@luabind@@@std@@@std@@IBEXXZ(void * this)  (a member function or a name that is not a C++ identifier: declare it properly)
char FUN_0052a870();
char FUN_0052a890();
char FUN_0052a980();
char FUN_0052aa70();
// void __cdecl ??$sort_heap@Viterator@?$vector@PAVcSession@@V?$allocator@PAVcSession@@@std@@@std@@P6A_NPBVcSession@@0@Z@std@@YAXViterator@?$vector@PAVcSession@@V?$allocator@PAVcSession@@@std@@@0@0P6A_NPBVcSession@@1@Z@Z(iterator param_1, iterator param_2, _func_bool_cSession_ptr_cSession_ptr * param_3)  (a member function or a name that is not a C++ identifier: declare it properly)
char FUN_0052acb0();
char FUN_0052ad50();
char FUN_0052af40();
char FUN_0052af90();
// type_info * * __cdecl ??$_Uninit_copy@Viterator@?$vector@PBVtype_info@@V?$allocator@PBVtype_info@@@std@@@std@@PAPBVtype_info@@V?$allocator@PBVtype_info@@@3@@std@@YAPAPBVtype_info@@Viterator@?$vector@PBVtype_info@@V?$allocator@PBVtype_info@@@std@@@0@0PAPBV1@AAV?$allocator@PBVtype_info@@@0@U_Nonscalar_ptr_iterator_tag@0@@Z(iterator param_1, iterator param_2, type_info * * param_3, allocator<type_info_const*> * param_4, _Nonscalar_ptr_iterator_tag param_5)  (a member function or a name that is not a C++ identifier: declare it properly)
// undefined Catch@0052b099()  (a member function or a name that is not a C++ identifier: declare it properly)
// void __cdecl ??$_Median@Viterator@?$vector@PAVCHull@ConvexDecomposition@@V?$allocator@PAVCHull@ConvexDecomposition@@@std@@@std@@VCHullSort@ConvexDecomposition@@@std@@YAXViterator@?$vector@PAVCHull@ConvexDecomposition@@V?$allocator@PAVCHull@ConvexDecomposition@@@std@@@0@00VCHullSort@ConvexDecomposition@@@Z(iterator param_1, iterator param_2, iterator param_3, CHullSort param_4)  (a member function or a name that is not a C++ identifier: declare it properly)
// uint __cdecl ??$_Make_heap@Viterator@?$vector@PAVCHull@ConvexDecomposition@@V?$allocator@PAVCHull@ConvexDecomposition@@@std@@@std@@HPAVCHull@ConvexDecomposition@@VCHullSort@5@@std@@YAXViterator@?$vector@PAVCHull@ConvexDecomposition@@V?$allocator@PAVCHull@ConvexDecomposition@@@std@@@0@0VCHullSort@ConvexDecomposition@@PAHPAPAVCHull@4@@Z(uint a1, uint a2, uint a3)  (a member function or a name that is not a C++ identifier: declare it properly)
char FUN_0052b1a0();
char FUN_0052b250();
char FUN_0052b290();
char FUN_0052b2f0();
char FUN_0052b370();
char FUN_0052b3d0();
char FUN_0052b450();
char FUN_0052b4b0();
char FUN_0052b510();
char FUN_0052b5d0();
char FUN_0052b640();
char FUN_0052b7e0();
char FUN_0052b850();
char FUN_0052b990();
char FUN_0052ba00();
char FUN_0052bc30();
int FUN_0052bc70();
int FUN_0052bd90();
char FUN_0052be00();
char FUN_0052be40();
char FUN_0052bea0();
char FUN_0052bf10();
char FUN_0052bfb0();
char FUN_0052c060();
char FUN_0052c0c0();
char FUN_0052c130();
int FUN_0052c170(int a1, float a2);  // __thiscall
char FUN_0052c400();
char FUN_0052c550();
char FUN_0052c5a0();
char FUN_0052c5f0();
char FUN_0052c640();
int FUN_0052c690(int a1, void* Src, int a3);  // __stdcall
// undefined Catch@0052c7e6()  (a member function or a name that is not a C++ identifier: declare it properly)
// undefined Catch@0052c7f2()  (a member function or a name that is not a C++ identifier: declare it properly)
char FUN_0052c7fb();
char FUN_0052c8c2();
// int __thiscall ??$_Ucopy@PAPBVtype_info@@@?$vector@PBVtype_info@@V?$allocator@PBVtype_info@@@std@@@std@@IAEPAPBVtype_info@@PAPBV2@00@Z(void * Src, void * a2)  (a member function or a name that is not a C++ identifier: declare it properly)
char FUN_0052c910();
char FUN_0052c950();

#endif
