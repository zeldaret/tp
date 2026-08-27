#ifndef C_SXYZ_H
#define C_SXYZ_H

#include <dolphin/mtx.h>

struct SVec {
    s16 x, y, z;
};

class csXyz : public SVec {
public:
    static const csXyz Zero;
    ~csXyz() {}
    csXyz() {}
    csXyz(s16, s16, s16);
#ifdef PLATFORM_PC
    csXyz(const SVec& v) { x = v.x; y = v.y; z = v.z; }
    csXyz& operator=(const SVec& v) { x = v.x; y = v.y; z = v.z; return *this; }
#endif
    csXyz operator+(csXyz&);
    void operator+=(csXyz&);
    csXyz operator-(csXyz&);
    csXyz operator*(f32);
    s16 GetX() const { return x; }
    s16 GetY() const { return y; }
    s16 GetZ() const { return z; }

    void set(s16 oX, s16 oY, s16 oZ) {
        x = oX;
        y = oY;
        z = oZ;
    }

    void setall(s16 val) {
        x = val;
        y = val;
        z = val;
    }
};

#endif /* C_SXYZ_H */
