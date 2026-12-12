import { EFormFactor } from "@/types/engine";
import type { TViewport } from "@/types/engine";

const phoneShortSide = 600;
const layoutDesktop = 1;
const layoutPhone = 2;

export function pickFormFactor(layoutSetting: number, screen: TViewport): EFormFactor {
  if (layoutSetting === layoutDesktop) return EFormFactor.Desktop;
  if (layoutSetting === layoutPhone) return EFormFactor.Phone;

  return Math.min(screen.width, screen.height) < phoneShortSide ? EFormFactor.Phone : EFormFactor.Desktop;
}
