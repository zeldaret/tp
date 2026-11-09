import { EMenuItem } from "@/types/mainMenu";
import { ERoute } from "@/types/router";

const returnItems: Readonly<Partial<Record<ERoute, EMenuItem>>> = {
  [ERoute.Saves]: EMenuItem.Load,
  [ERoute.Settings]: EMenuItem.Settings,
};

export function returnItem(from: ERoute | null): EMenuItem | undefined {
  return from ? returnItems[from] : undefined;
}
