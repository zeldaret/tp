import type { TUiScale } from "@/types/engine";
import { ESettingsNav } from "@/types/settings";
import type { TSettingsLayout } from "@/types/settings";
import { pageContent, snapBox } from "@/engine/boxes";
import { panelBody } from "@/utils/panels/panelBody";

export function phoneSettingsLayout(ui: TUiScale): TSettingsLayout {
  const { px } = ui;
  const content = pageContent(ui);
  const railWidth = px(260);
  const columnGap = px(20);
  const rail = snapBox({ left: content.left, top: content.top, width: railWidth, height: content.height });
  const listLeft = content.left + railWidth + columnGap;
  const list = snapBox({ left: listLeft, top: content.top, width: content.left + content.width - listLeft, height: content.height });
  const body = panelBody(ui, list, false);

  return {
    nav: { kind: ESettingsNav.Rail, box: rail, font: px(24), tabHeight: px(88), tabGap: px(10) },
    list,
    listBody: { left: 0, top: 0, width: body.width, height: body.height },
    rowFont: px(24),
    headerFont: px(20),
    rowHeight: px(88),
    headerHeight: px(52),
    rowGap: px(6),
  };
}
