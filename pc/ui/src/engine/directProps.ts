import { handleOf } from "@getcreact/creact";
import type { CrElement, CrNodeHandle } from "@getcreact/creact";
import type { TDirectEngine } from "@/types/engine";

function directEngine(): TDirectEngine | null {
  const engine = (globalThis as { __cr_engine?: TDirectEngine }).__cr_engine;
  return engine && typeof engine.setProps === "function" ? engine : null;
}

export function hasDirectEngine(): boolean {
  return directEngine() !== null;
}

export function setDirectProps(element: CrElement | null, propsJson: string): void {
  if (element === null) return;
  directEngine()?.setProps(handleOf(element) as CrNodeHandle, propsJson);
}
