import type { TKeyListener } from "@/types/input";

export function isTopListener(listeners: readonly TKeyListener[], listener: TKeyListener): boolean {
  return listeners.every(
    (other) => other === listener || other.layer < listener.layer || (other.layer === listener.layer && other.id < listener.id),
  );
}
