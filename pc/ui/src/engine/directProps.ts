import type { CrNodeHandle } from "creact";
import type { TDirectEngine } from "@/types/engine";

function directEngine(): TDirectEngine | null {
  const engine = (globalThis as { __cr_engine?: TDirectEngine }).__cr_engine;
  return engine && typeof engine.setProps === "function" ? engine : null;
}

export function hasDirectEngine(): boolean {
  return directEngine() !== null;
}

export function setDirectProps(handle: CrNodeHandle | null, propsJson: string): void {
  if (handle === null) return;
  directEngine()?.setProps(handle, propsJson);
}
