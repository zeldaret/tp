import type { TUiScale } from "@/types/engine";
import type { TBox } from "@/types/layout";
import type { TMapLoaderLayout } from "@/types/mapLoader";
import { takeBottom, takeTop } from "@/engine/boxes";

export function pauseMapLoaderLayout({ px }: TUiScale, body: TBox): TMapLoaderLayout {
  const [tabs, afterTabs] = takeTop(body, px(50), px(22));
  const [rest, footer] = takeBottom(afterTabs, px(68), 0);
  const [content, notice] = takeBottom(rest, px(30), px(10));

  return {
    tabs,
    body: content,
    notice,
    footer,
    tabFont: px(19),
    rowHeight: px(42),
    headerHeight: px(36),
    font: px(18),
    buttonWidth: px(200),
    buttonHeight: px(50),
  };
}
