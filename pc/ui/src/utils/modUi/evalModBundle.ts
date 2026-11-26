import type { ComponentType } from "react";

export type TModUiEntry = {
  Panel: ComponentType<any>;
  title?: string;
};

export type TModUiKind = "panel" | "popup";

export function evalModBundle(source: string, modId: string, kind: TModUiKind): TModUiEntry | null {
  const slot: { entry: TModUiEntry | null } = { entry: null };
  const register = (id: string, next: TModUiEntry) => {
    if (id === modId) slot.entry = next;
  };

  const global = globalThis as any;
  if (kind === "panel") {
    global.__cr_mod_register = register;
    global.__cr_mod_register_panel = register;
  } else {
    global.__cr_mod_register_popup = register;
  }

  new Function(source)();
  return slot.entry?.Panel ? slot.entry : null;
}
