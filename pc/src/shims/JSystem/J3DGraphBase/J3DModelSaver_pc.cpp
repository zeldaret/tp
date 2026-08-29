/**
 * j3d_debug_pc.cpp
 *
 * PC stub implementations for J3D debug features.
 */

#include <dolphin/types.h>

class J3DModel;
enum J3DBinaryDisplayListSaverFlag {};

class J3DModelSaverDataBase {
public:
    static void saveBinaryDisplayList(J3DModel const*, J3DBinaryDisplayListSaverFlag, u32);
};

void J3DModelSaverDataBase::saveBinaryDisplayList(J3DModel const*, J3DBinaryDisplayListSaverFlag, u32) {
    // No-op on PC
}
