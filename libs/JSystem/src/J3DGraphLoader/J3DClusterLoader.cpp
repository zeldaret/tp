//
// J3DClusterLoader
//

#include "JSystem/JSystem.h" // IWYU pragma: keep

#include "JSystem/J3DGraphLoader/J3DClusterLoader.h"
#include "JSystem/J3DGraphAnimator/J3DSkinDeform.h"
#include "JSystem/JSupport/JSupport.h"
#include "JSystem/JKernel/JKRHeap.h"
#include <dolphin/os.h>
#include <cstring>

#if PLATFORM_PC
// disc layout (32bit offsets), native structs differ on 64bit
struct J3DClusterFileData {
    f32 mMaxAngle;
    f32 mMinAngle;
    u32 mClusterKey;
    u8 mFlags;
    u8 field_0xd[3];
    u16 mKeyNum;
    u16 mPosNum;
    u16 field_0x14;
    u16 field_0x16;
    u32 field_0x18;
    u32 mClusterVertex;
    u32 mDeformer;
};

struct J3DClusterKeyFileData {
    u16 mPosNum;
    u16 mNrmNum;
    u32 field_0x4;
    u32 field_0x8;
};

struct J3DClusterVertexFileData {
    u16 mNum;
    u32 field_0x4;
    u32 field_0x8;
};

template <typename T, typename F>
static T* resolveClusterRecord(T* base, u32 baseOffset, u32 offset) {
    return offset == 0 ? NULL : &base[(offset - baseOffset) / sizeof(F)];
}
#endif

void* J3DClusterLoaderDataBase::load(const void* i_data) {
    J3D_ASSERT_NULLPTR(41, i_data);
    const JUTDataFileHeader* fileHeader = (JUTDataFileHeader*)i_data;
    if (fileHeader->mMagic == 'J3D1' && fileHeader->mType == 'bls1') {
        J3DClusterLoader_v15 loader;
        return loader.load(i_data);
    } else if (fileHeader->mMagic == 'J3D2' && fileHeader->mType == 'bls2') {
        return NULL;
    }
    return NULL;
}

J3DClusterLoader_v15::J3DClusterLoader_v15() {}

J3DClusterLoader_v15::~J3DClusterLoader_v15() {}

void* J3DClusterLoader_v15::load(const void* i_data) {
    J3D_ASSERT_NULLPTR(98, i_data);
    mpDeformData = JKR_NEW J3DDeformData();

    const JUTDataFileHeader* fileHeader = (JUTDataFileHeader*)i_data;
    const JUTDataBlockHeader* block = &fileHeader->mFirstBlock;
    for (int i = 0; i < fileHeader->mBlockNum; i++) {
        switch (block->mType) {
        case 'CLS1':
            readCluster((J3DClusterBlock*)block);
            break;
        default:
            OSReport("Unknown data block\n");
            break;
        }
        block = (JUTDataBlockHeader*)((u8*)block + block->mSize);
    }

    return mpDeformData;
}

void J3DClusterLoader_v15::readCluster(const J3DClusterBlock* block) {
    J3D_ASSERT_NULLPTR(147, block);
    mpDeformData->mClusterNum = block->mClusterNum;
    mpDeformData->mClusterKeyNum = block->mClusterKeyNum;
    mpDeformData->mVtxPosNum = block->mVtxPosNum;
    mpDeformData->mVtxNrmNum = block->mVtxNrmNum;
    mpDeformData->mClusterVertexNum = block->mClusterVertexNum;

    if (block->mClusterName != NULL) {
        mpDeformData->mClusterName =
            JKR_NEW JUTNameTab(JSUConvertOffsetToPtr<ResNTAB>(block, block->mClusterName));
    } else {
        mpDeformData->mClusterName = NULL;
    }
    if (block->mClusterKeyName != NULL) {
        mpDeformData->mClusterKeyName =
            JKR_NEW JUTNameTab(JSUConvertOffsetToPtr<ResNTAB>(block, block->mClusterKeyName));
    } else {
        mpDeformData->mClusterKeyName = NULL;
    }

    mpDeformData->mVtxPos = JSUConvertOffsetToPtr<f32>(block, block->mVtxPos);
    mpDeformData->mVtxNrm = JSUConvertOffsetToPtr<f32>(block, block->mVtxNrm);

#if PLATFORM_PC
    const J3DClusterFileData* fileClusters =
        JSUConvertOffsetToPtr<J3DClusterFileData>(block, block->mClusterPointer);
    const J3DClusterKeyFileData* fileKeys =
        JSUConvertOffsetToPtr<J3DClusterKeyFileData>(block, block->mClusterKeyPointer);
    const J3DClusterVertexFileData* fileVertices =
        JSUConvertOffsetToPtr<J3DClusterVertexFileData>(block, block->mClusterVertex);
    mpDeformData->mClusterPointer = JKR_NEW_ARRAY(J3DCluster, mpDeformData->getClusterNum());
    mpDeformData->mClusterKeyPointer = JKR_NEW_ARRAY(J3DClusterKey, mpDeformData->getClusterKeyNum());
    mpDeformData->mClusterVertex = JKR_NEW_ARRAY(J3DClusterVertex, mpDeformData->mClusterVertexNum);

    for (int i = 0; i < mpDeformData->getClusterKeyNum(); i++) {
        J3DClusterKey* clusterKey = &mpDeformData->mClusterKeyPointer[i];
        clusterKey->mPosNum = fileKeys[i].mPosNum;
        clusterKey->mNrmNum = fileKeys[i].mNrmNum;
        clusterKey->field_0x4 = JSUConvertOffsetToPtr<u16>(block, fileKeys[i].field_0x4);
        clusterKey->field_0x8 = JSUConvertOffsetToPtr<u16>(block, fileKeys[i].field_0x8);
    }

    for (int i = 0; i < mpDeformData->mClusterVertexNum; i++) {
        J3DClusterVertex* clusterVertex = &mpDeformData->mClusterVertex[i];
        clusterVertex->mNum = fileVertices[i].mNum;
        clusterVertex->field_0x4 = JSUConvertOffsetToPtr<u16>(block, fileVertices[i].field_0x4);
        clusterVertex->field_0x8 = JSUConvertOffsetToPtr<u16>(block, fileVertices[i].field_0x8);
    }

    for (int i = 0; i < mpDeformData->getClusterNum(); i++) {
        const J3DClusterFileData* fileCluster = &fileClusters[i];
        J3DCluster* cluster = &mpDeformData->mClusterPointer[i];
        cluster->mMaxAngle = fileCluster->mMaxAngle;
        cluster->mMinAngle = fileCluster->mMinAngle;
        cluster->mClusterKey = resolveClusterRecord<J3DClusterKey, J3DClusterKeyFileData>(
            mpDeformData->mClusterKeyPointer, block->mClusterKeyPointer, fileCluster->mClusterKey);
        cluster->mFlags = fileCluster->mFlags;
        cluster->mKeyNum = fileCluster->mKeyNum;
        cluster->mPosNum = fileCluster->mPosNum;
        cluster->field_0x14 = fileCluster->field_0x14;
        cluster->field_0x16 = fileCluster->field_0x16;
        cluster->field_0x18 = JSUConvertOffsetToPtr<u16>(block, fileCluster->field_0x18);
        cluster->mClusterVertex = resolveClusterRecord<J3DClusterVertex, J3DClusterVertexFileData>(
            mpDeformData->mClusterVertex, block->mClusterVertex, fileCluster->mClusterVertex);
#else
    uintptr_t clusterPointer = (uintptr_t)block->mClusterPointer;
    int clusterKeyPointerSize = (intptr_t)block->mClusterKeyPointer - (intptr_t)block->mClusterPointer;
    int clusterVertexPointerSize = (intptr_t)block->mClusterVertex - (intptr_t)block->mClusterPointer;
    int vtxPosSize = (intptr_t)block->mVtxPos - (intptr_t)block->mClusterPointer;
    u8* arr = JKR_NEW_ARRAY_ARGS(u8, vtxPosSize, 0x20);
    memcpy(arr, JSUConvertOffsetToPtr<J3DCluster>(block, block->mClusterPointer), vtxPosSize);
    mpDeformData->mClusterPointer = (J3DCluster*)arr;
    mpDeformData->mClusterKeyPointer = (J3DClusterKey*)&arr[clusterKeyPointerSize];
    mpDeformData->mClusterVertex = (J3DClusterVertex*)&arr[clusterVertexPointerSize];

    for (int i = 0; i < mpDeformData->getClusterNum(); i++) {
        J3DCluster* cluster = &mpDeformData->mClusterPointer[i];
        cluster->mClusterKey = JSUConvertOffsetToPtr<J3DClusterKey>(arr - clusterPointer, cluster->mClusterKey);
        cluster->field_0x18 = JSUConvertOffsetToPtr<u16>(block, cluster->field_0x18);
        cluster->mClusterVertex =
            JSUConvertOffsetToPtr<J3DClusterVertex>(arr - clusterPointer, cluster->mClusterVertex);
#endif
        J3DDeformer* deformer = JKR_NEW J3DDeformer(mpDeformData);
        if (cluster->field_0x14 != 0) {
            deformer->field_0xc = JKR_NEW_ARRAY(f32, cluster->field_0x14 * 3);
        } else {
            deformer->field_0xc = NULL;
        }
        deformer->mFlags = cluster->mFlags;
        deformer->field_0x8 = JKR_NEW_ARRAY(f32, cluster->mKeyNum);
        cluster->setDeformer(deformer);
    }

#if !PLATFORM_PC
    for (int i = 0; i < mpDeformData->getClusterKeyNum(); i++) {
        J3DClusterKey* clusterKey = &mpDeformData->mClusterKeyPointer[i];
        clusterKey->field_0x4 = JSUConvertOffsetToPtr<u16>(block, clusterKey->field_0x4);
        clusterKey->field_0x8 = JSUConvertOffsetToPtr<u16>(block, clusterKey->field_0x8);
    }

    for (int i = 0; i < mpDeformData->mClusterVertexNum; i++) {
        J3DClusterVertex* clusterVertex = &mpDeformData->mClusterVertex[i];
        clusterVertex->field_0x4 = JSUConvertOffsetToPtr<u16>(block, clusterVertex->field_0x4);
        clusterVertex->field_0x8 = JSUConvertOffsetToPtr<u16>(block, clusterVertex->field_0x8);
    }

    DCStoreRange(arr, vtxPosSize);
#endif
}
