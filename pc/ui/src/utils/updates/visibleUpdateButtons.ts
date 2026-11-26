import { EUpdatePhase } from "@/types/updates";
import type { TUpdateButton, TUpdateState } from "@/types/updates";
import { checkButtons, installButtons, manualButtons, restartButtons } from "@/parts/updates/updateButtons";

const noButtons: readonly TUpdateButton[] = [];

export function visibleUpdateButtons(state: TUpdateState | null): readonly TUpdateButton[] {
  if (!state) return noButtons;

  switch (state.phase) {
    case EUpdatePhase.Available:
      return state.canInstall ? installButtons : manualButtons;
    case EUpdatePhase.Installed:
      return restartButtons;
    case EUpdatePhase.Idle:
    case EUpdatePhase.UpToDate:
    case EUpdatePhase.Failed:
      return checkButtons;
  }

  return noButtons;
}
