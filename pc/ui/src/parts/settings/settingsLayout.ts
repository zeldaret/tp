import type { TUiScale } from "@/types/engine";
import type { TSettingsLayout } from "@/types/settings";
import { pageContent, snapBox, takeTop } from "@/engine/boxes";
import { panelBody } from "@/utils/panels/panelBody";

export function settingsLayout(ui: TUiScale): TSettingsLayout {
  const { px } = ui;
  const content = pageContent(ui);
  const [tabs, rest] = takeTop(content, px(54), px(30));
  const gap = px(32);
  const listWidth = Math.round((rest.width - gap) * 0.62);
  const list = snapBox({ left: rest.left, top: rest.top, width: listWidth, height: rest.height });
  const detail = snapBox({ left: rest.left + listWidth + gap, top: rest.top, width: rest.width - listWidth - gap, height: rest.height });
  const body = panelBody(ui, list, false);

  return {
    tabs,
    list,
    listBody: { left: 0, top: 0, width: body.width, height: body.height },
    detail,
    tabFont: px(19),
    rowFont: px(22),
    headerFont: px(16),
    rowHeight: px(60),
    headerHeight: px(44),
    rowGap: px(6),
  };
}
