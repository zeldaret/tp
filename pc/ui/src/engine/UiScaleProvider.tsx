import type { ReactNode } from "react";
import { UiScaleContext } from "@/hooks/system/useUiScale";
import { useViewport } from "@/hooks/system/useViewport";
import { useSettings } from "@/hooks/settings/useSettings";

const baseWidth = 1920;
const baseHeight = 1080;

export interface IUiScaleProviderProps {
  children: ReactNode;
}

export function UiScaleProvider({ children }: IUiScaleProviderProps) {
  const screen = useViewport();
  const settings = useSettings();
  const menuScale = typeof settings.values["game.creact_ui_scale"] === "number" ? settings.values["game.creact_ui_scale"] : 1.0;
  const scale = Math.min(screen.width / baseWidth, screen.height / baseHeight) * menuScale;
  const px = (basePixels: number): number => Math.round(basePixels * scale);

  return <UiScaleContext.Provider value={{ screen, scale, px }}>{children}</UiScaleContext.Provider>;
}
