import { EFormFactor } from "@/types/engine";
import type { TViewport } from "@/types/engine";

const phoneShortSide = 600;
const layoutDesktop = 1;
const layoutPhone = 2;

export function pickFormFactor(layoutSetting: number, screen: TViewport, displayScale: number): EFormFactor {
  if (layoutSetting === layoutDesktop) return EFormFactor.Desktop;
  if (layoutSetting === layoutPhone) return EFormFactor.Phone;

  const shortSide = Math.min(screen.width, screen.height) / displayScale;
  return shortSide < phoneShortSide ? EFormFactor.Phone : EFormFactor.Desktop;
}
