import { EMenuItem } from "@/types/mainMenu";
import { ERoute } from "@/types/router";

const returnItems: Readonly<Partial<Record<ERoute, EMenuItem>>> = {
  [ERoute.Saves]: EMenuItem.Load,
  [ERoute.Settings]: EMenuItem.Settings,
  [ERoute.Mods]: EMenuItem.Mods,
  [ERoute.Updates]: EMenuItem.More,
  [ERoute.Screenshots]: EMenuItem.Screenshots,
};

export function returnItem(from: ERoute | null): EMenuItem | undefined {
  return from ? returnItems[from] : undefined;
}
