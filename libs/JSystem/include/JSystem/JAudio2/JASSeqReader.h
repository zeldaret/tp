#ifndef JASSEQREADER_H
#define JASSEQREADER_H

#include <dolphin/types.h>

#define JAS_SEQ_STACK_SIZE 8

/**
 * @ingroup jsystem-jaudio
 * 
 */
class JASSeqReader {
public:
    JASSeqReader() { init(); }
    void init();
    void init(void*);
    bool call(u32);
    bool loopStart(u32);
    bool loopEnd();
    bool ret();
    int readMidiValue();

    void jump(u32 param_1) {
        mCurPos = mBase + param_1;
    }

    void jump(void* param_1) {
        mCurPos = (u8*)param_1;
    }

    u32 get24(u32 param_0) const {
#if PLATFORM_PC
        return BSWAP32(*(u32*)(mBase + param_0 - 1)) & 0xffffff;
#else
        return (*(u32*)(mBase + param_0 - 1)) & 0xffffff;
#endif
    }

    u32* getBase() { return (u32*)mBase; }
    void* getAddr(u32 param_0) { return mBase + param_0; }
    u8 getByte(u32 param_0) const { return *(mBase + param_0); }
#if PLATFORM_PC
    u16 get16(u32 param_0) const { return BSWAP16(*(u16*)(mBase + param_0)); }
    u32 get32(u32 param_0) const { return BSWAP32(*(u32*)(mBase + param_0)); }
#else
    u16 get16(u32 param_0) const { return *(u16*)(mBase + param_0); }
    u32 get32(u32 param_0) const { return *(u32*)(mBase + param_0); }
#endif
    u8* getCur() { return mCurPos; }
    u32 readByte() { return *mCurPos++; }
    u32 read16() {
#ifdef __MWERKS__
        return *((u16*)mCurPos)++;
#else
        u16* value = (u16*)mCurPos;
        mCurPos += 2;
#if PLATFORM_PC
        return BSWAP16(*value);
#else
        return *value;
#endif
#endif
    }
    u32 read24() {
        mCurPos--;
#ifdef __MWERKS__
        return (*((u32*)mCurPos)++) & 0x00ffffff;
#else
        u32* value = (u32*)mCurPos;
        mCurPos += 4;
#if PLATFORM_PC
        return BSWAP32(*value) & 0x00ffffff;
#else
        return (*value) & 0x00ffffff;
#endif
#endif
    }
    u16 getLoopCount() const { 
        if (mCurStackDepth == 0) {
            return 0;
         } 
         return mLoopCount[mCurStackDepth - 1];
    }

    /* 0x00 */ u8* mBase;
    /* 0x04 */ u8* mCurPos;
    /* 0x08 */ u32 mCurStackDepth;
    /* 0x0C */ u16* mReturnAddr[JAS_SEQ_STACK_SIZE];
    /* 0x2C */ u16 mLoopCount[JAS_SEQ_STACK_SIZE];
};

#endif /* JASSEQREADER_H */
