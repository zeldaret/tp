import type React from "react";
import { bindModUiComponents, ensureModUiKit } from "@/modUi";

export function bindModReact(react: typeof React): void {
  const global = globalThis as any;
  global.__CREACT_REACT__ = react;
  if (!global.React) global.React = react;
  ensureModUiKit();
  bindModUiComponents();
}
