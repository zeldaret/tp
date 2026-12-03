import { EModUiKind } from "@/types/modUi";
import type { TModRegister, TModUiEntry } from "@/types/modUi";
import { installModUi } from "./installModUi";
import { modGlobals } from "./modGlobals";

export function evalModBundle(source: string, modId: string, kind: EModUiKind): TModUiEntry | null {
  const found: { entry?: TModUiEntry } = {};
  const register: TModRegister = (id, entry) => {
    if (id === modId) found.entry = entry;
  };

  installModUi();
  if (kind === EModUiKind.Panel) {
    modGlobals.__cr_mod_register = register;
    modGlobals.__cr_mod_register_panel = register;
  } else {
    modGlobals.__cr_mod_register_popup = register;
  }

  new Function(source)();
  return found.entry?.Panel ? found.entry : null;
}
