import type { TUiScale } from "@/types/engine";
import type { TModsPacksLayout } from "@/types/modsPacks";
import { pageContent, takeTop } from "@/engine/boxes";

export function modsPacksLayout(ui: TUiScale): TModsPacksLayout {
  const { px } = ui;
  const [tabs, body] = takeTop(pageContent(ui), px(54), px(30));

  return { tabs, body, tabFont: px(19) };
}
