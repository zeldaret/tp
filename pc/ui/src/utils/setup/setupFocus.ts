import { ESetupAction } from "@/types/setup";
import type { TSetupButton } from "@/types/setup";

const preferred: readonly ESetupAction[] = [ESetupAction.Continue, ESetupAction.Retry, ESetupAction.Extract];

export function setupFocus(buttons: readonly TSetupButton[]): number {
  const index = buttons.findIndex((button) => preferred.includes(button.action) && !button.disabled);

  return Math.max(0, index);
}
