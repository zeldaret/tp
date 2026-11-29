import { ERoute } from "@/types/router";

const linkRoutes: ReadonlySet<ERoute> = new Set([
  ERoute.MainMenu,
  ERoute.Mods,
  ERoute.Pause,
  ERoute.Saves,
  ERoute.Settings,
  ERoute.PauseSettings,
  ERoute.Updates,
]);

export function opensModLinks(route: ERoute): boolean {
  return linkRoutes.has(route);
}
