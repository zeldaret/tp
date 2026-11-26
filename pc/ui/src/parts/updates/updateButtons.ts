import { EUpdateAction } from "@/types/updates";
import type { TUpdateButton } from "@/types/updates";

export const installButtons: readonly TUpdateButton[] = [{ label: "Install", action: EUpdateAction.Install }];

export const manualButtons: readonly TUpdateButton[] = [{ label: "Open Release Page", action: EUpdateAction.OpenPage }];

export const restartButtons: readonly TUpdateButton[] = [{ label: "Restart", action: EUpdateAction.Restart }];

export const checkButtons: readonly TUpdateButton[] = [{ label: "Check Again", action: EUpdateAction.Check }];

export const promptInstallButtons: readonly TUpdateButton[] = [
  { label: "Update", action: EUpdateAction.Install },
  { label: "Skip", action: EUpdateAction.Skip },
];

export const promptManualButtons: readonly TUpdateButton[] = [
  { label: "Open Release Page", action: EUpdateAction.OpenPage },
  { label: "Skip", action: EUpdateAction.Skip },
];

export const continueButtons: readonly TUpdateButton[] = [{ label: "Continue", action: EUpdateAction.Skip }];
