/**
 * f_pc_method.cpp
 * Framework - Process Method
 */

#include "f_pc/f_pc_method.h"

int fpcMtd_Method(process_method_func i_method, void* i_process) {
    if (i_method != NULL) {
        int result = i_method(i_process);
#if PLATFORM_PC
        return result & 0xFF;
#else
        return result;
#endif
    } else {
        return 1;
    }
}

int fpcMtd_Execute(process_method_class* i_methods, void* i_process) {
#if PLATFORM_PC
    if (i_methods == NULL) {
        return 1;
    }
#endif
    return fpcMtd_Method(i_methods->execute_method, i_process);
}

int fpcMtd_IsDelete(process_method_class* i_methods, void* i_process) {
#if PLATFORM_PC
    if (i_methods == NULL) {
        return 1;
    }
#endif
    return fpcMtd_Method(i_methods->is_delete_method, i_process);
}

int fpcMtd_Delete(process_method_class* i_methods, void* i_process) {
#if PLATFORM_PC
    if (i_methods == NULL) {
        return 1;
    }
#endif
    return fpcMtd_Method(i_methods->delete_method, i_process);
}

int fpcMtd_Create(process_method_class* i_methods, void* i_process) {
#if PLATFORM_PC
    if (i_methods == NULL) {
        return 1;
    }
#endif
    return fpcMtd_Method(i_methods->create_method, i_process);
}
