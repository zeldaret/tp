import type { TUiScale } from "@/types/engine";
import type { TBox } from "@/types/layout";
import type { TModsLayout } from "@/types/mods";
import { snapBox, takeTop } from "@/engine/boxes";
import { panelBody } from "@/utils/panels/panelBody";

export function modsLayout(ui: TUiScale, content: TBox): TModsLayout {
  const { px } = ui;
  const buttonHeight = px(56);
  const buttonGap = px(12);
  const headButtonWidth = px(260);
  const sideGap = px(32);

  const [head, rest] = takeTop(content, px(54), px(30));
  const headActionsWidth = headButtonWidth * 3 + buttonGap * 2;
  const headActions = snapBox({ left: head.left + head.width - headActionsWidth, top: head.top, width: headActionsWidth, height: head.height });
  const folder = snapBox({ left: head.left + head.width - headButtonWidth, top: head.top, width: headButtonWidth, height: head.height });
  const summary = { left: head.left, top: head.top, width: head.width - headActionsWidth - sideGap, height: head.height };

  const listWidth = Math.round((rest.width - sideGap) * 0.6);
  const list = snapBox({ left: rest.left, top: rest.top, width: listWidth, height: rest.height });
  const side = snapBox({ left: rest.left + listWidth + sideGap, top: rest.top, width: rest.width - listWidth - sideGap, height: rest.height });
  const body = panelBody(ui, list, false);

  return {
    content,
    summary,
    headActions,
    folder,
    list,
    listBody: { left: 0, top: 0, width: body.width, height: body.height },
    side,
    detail: side,
    rowHeight: px(88),
    rowGap: px(8),
    rowFont: px(22),
    buttonHeight,
    headButtonWidth,
    buttonGap,
    buttonFont: px(20),
    smallFont: px(16),
  };
}
