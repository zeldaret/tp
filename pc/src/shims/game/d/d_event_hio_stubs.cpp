/**
 * d_event_hio_stubs.cpp
 *
 * PC stubs for event manager HIO (Host IO) debug classes.
 */

#include <dolphin/types.h>

// Macro to define a basic HIO stub class with vtable
#define DEFINE_HIO_STUB(ClassName) \
    class ClassName { \
    public: \
        ClassName(); \
        virtual ~ClassName(); \
    }; \
    ClassName::ClassName() {} \
    ClassName::~ClassName() {}

// Event manager HIO stubs
DEFINE_HIO_STUB(dEvM_bit_HIO_c)
DEFINE_HIO_STUB(dEvM_play_HIO_c)
DEFINE_HIO_STUB(dEvM_reg_HIO_c)
DEFINE_HIO_STUB(dEvM_root_bit_HIO_c)
DEFINE_HIO_STUB(dEvM_root_reg_HIO_c)
