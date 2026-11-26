import type { TUiScale } from "@/types/engine";
import type { TBox } from "@/types/layout";
import type { TThemesLayout } from "@/types/themes";
import { snapBox, splitRow, takeTop } from "@/engine/boxes";
import { panelBody } from "@/utils/panels/panelBody";

export function themesLayout(ui: TUiScale, content: TBox): TThemesLayout {
  const { px } = ui;
  const buttonHeight = px(56);
  const buttonGap = px(12);
  const headButtonWidth = px(260);
  const sideGap = px(32);

  const [head, rest] = takeTop(content, px(54), px(30));
  const headActionsWidth = headButtonWidth * 2 + buttonGap;
  const headActions = snapBox({ left: head.left + head.width - headActionsWidth, top: head.top, width: headActionsWidth, height: head.height });
  const summary = { left: head.left, top: head.top, width: head.width - headActionsWidth - sideGap, height: head.height };

  const [list, side] = splitRow(rest, 0.6, sideGap);
  const [preview, detail] = takeTop(side, Math.round(side.height * 0.38), px(18));
  const body = panelBody(ui, list, false);

  return {
    head,
    headActions,
    summary,
    list,
    listBody: { left: 0, top: 0, width: body.width, height: body.height },
    preview,
    detail,
    rowHeight: px(66),
    rowFont: px(23),
    rowGap: px(8),
    buttonHeight,
    headButtonWidth,
    buttonGap,
    buttonFont: px(20),
  };
}
