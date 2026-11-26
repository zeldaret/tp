import { createContext, useContext } from "react";
import type { TUiScale } from "@/types/engine";

export const UiScaleContext = createContext<TUiScale | null>(null);

export function useUiScale(): TUiScale {
  const uiScale = useContext(UiScaleContext);
  if (!uiScale) throw new Error("useUiScale: no UiScaleProvider above this component");

  return uiScale;
}
