import { EFormFactor } from "@/types/engine";
import type { TUiScale } from "@/types/engine";

export function typingLift({ formFactor, px }: TUiScale, fieldTop: number | null): number {
  if (formFactor !== EFormFactor.Phone || fieldTop === null) return 0;

  return Math.max(0, fieldTop - px(20));
}
