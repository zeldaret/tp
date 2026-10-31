import type { ReactNode } from "react";
import { UiScaleContext } from "@/hooks/system/useUiScale";
import { useViewport } from "@/hooks/system/useViewport";

const baseWidth = 1920;
const baseHeight = 1080;

export interface IUiScaleProviderProps {
  children: ReactNode;
}

export function UiScaleProvider({ children }: IUiScaleProviderProps) {
  const screen = useViewport();
  const scale = Math.min(screen.width / baseWidth, screen.height / baseHeight);
  const px = (basePixels: number): number => Math.round(basePixels * scale);

  return <UiScaleContext.Provider value={{ screen, scale, px }}>{children}</UiScaleContext.Provider>;
}
