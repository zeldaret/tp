#ifndef CR_MOD_AUGMENT_MODULES_HPP
#define CR_MOD_AUGMENT_MODULES_HPP

struct lua_State;

namespace cr::mod {
    int openAugmentNative(lua_State *L);

    int openAugmentMixin(lua_State *L);

    int openAugmentHook(lua_State *L);

    void registerAugmentModules();
}

#endif
