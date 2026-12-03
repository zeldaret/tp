import { EBridgeEvent } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";
import { EMenuScreen, ERoute } from "@/types/router";

const screenRoutes: Readonly<Record<string, ERoute>> = {
  [EMenuScreen.Main]: ERoute.MainMenu,
  [EMenuScreen.Pause]: ERoute.Pause,
  [EMenuScreen.Freecam]: ERoute.Freecam,
};

export function menuRoute(event: TEvent): ERoute | null {
  if (event.type === EBridgeEvent.MenuClose) return ERoute.Game;
  if (event.type === EBridgeEvent.MenuOpen) return screenRoutes[event.screen] ?? null;

  return null;
}
