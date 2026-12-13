import type { TUiScale } from "@/types/engine";
import type { TBox } from "@/types/layout";
import { ESettingsNav } from "@/types/settings";
import type { TSettingsLayout } from "@/types/settings";
import { snapBox, takeTop } from "@/engine/boxes";
import { panelBody } from "@/utils/panels/panelBody";

export function settingsLayout(ui: TUiScale, area: TBox, listWidth: number): TSettingsLayout {
  const { px } = ui;
  const [tabs, rest] = takeTop(area, px(54), px(30));
  const list = snapBox({ left: rest.left, top: rest.top, width: listWidth, height: rest.height });
  const body = panelBody(ui, list, false);

  return {
    nav: { kind: ESettingsNav.Tabs, box: tabs, font: px(19) },
    list,
    listBody: { left: 0, top: 0, width: body.width, height: body.height },
    rowFont: px(22),
    headerFont: px(16),
    rowHeight: px(60),
    headerHeight: px(44),
    rowGap: px(6),
  };
}
