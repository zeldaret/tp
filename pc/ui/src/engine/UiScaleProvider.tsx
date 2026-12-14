import type { ReactNode } from "react";
import { EFormFactor } from "@/types/engine";
import type { TSafeArea, TViewport } from "@/types/engine";
import { UiScaleContext } from "@/hooks/system/useUiScale";
import { useViewport } from "@/hooks/system/useViewport";
import { useSafeArea } from "@/hooks/system/useSafeArea";
import { useDisplayScale } from "@/hooks/system/useDisplayScale";
import { useSettings } from "@/hooks/settings/useSettings";
import { pickFormFactor } from "@/utils/engine/pickFormFactor";

const desktopBase: TViewport = { width: 1920, height: 1080 };
const phoneBase: TViewport = { width: 1280, height: 720 };

export interface IUiScaleProviderProps {
  children: ReactNode;
}

function settingNumber(value: unknown, fallback: number): number {
  return typeof value === "number" ? value : fallback;
}

export function UiScaleProvider({ children }: IUiScaleProviderProps) {
  const screen = useViewport();
  const insets = useSafeArea();
  const displayScale = useDisplayScale();
  const settings = useSettings();
  const menuScale = settingNumber(settings.values["game.creact_ui_scale"], 1.0);
  const formFactor = pickFormFactor(settingNumber(settings.values["game.ui_form_factor"], 0), screen, displayScale);
  const base = formFactor === EFormFactor.Phone ? phoneBase : desktopBase;
  const scale = Math.min(screen.width / base.width, screen.height / base.height) * menuScale;
  const px = (basePixels: number): number => Math.round(basePixels * scale);
  const frame: TViewport = { width: screen.width / scale, height: screen.height / scale };
  const safeArea: TSafeArea = {
    top: insets.top / scale,
    right: insets.right / scale,
    bottom: insets.bottom / scale,
    left: insets.left / scale,
  };

  return <UiScaleContext.Provider value={{ screen, scale, px, formFactor, frame, safeArea }}>{children}</UiScaleContext.Provider>;
}
