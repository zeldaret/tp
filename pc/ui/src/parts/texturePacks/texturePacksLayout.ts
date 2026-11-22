import type { TUiScale } from "@/types/engine";
import type { TBox } from "@/types/layout";
import type { TTexturePacksLayout } from "@/types/texturePacks";
import { snapBox, splitRow, takeTop } from "@/engine/boxes";
import { panelBody } from "@/utils/panels/panelBody";

export function texturePacksLayout(ui: TUiScale, content: TBox): TTexturePacksLayout {
  const { px } = ui;
  const buttonHeight = px(56);
  const buttonGap = px(12);
  const headButtonWidth = px(260);
  const [head, rest] = takeTop(content, px(54), px(30));
  const headActionsWidth = headButtonWidth * 2 + buttonGap;
  const headActions = snapBox({ left: head.left + head.width - headActionsWidth, top: head.top, width: headActionsWidth, height: head.height });
  const [list, side] = splitRow(rest, 0.6, px(32));
  const body = panelBody(ui, list, false);
  const [preview, detailBelowPreview] = takeTop(side, side.height * 0.34, px(18));

  return {
    head,
    headActions,
    list,
    listBody: { left: 0, top: 0, width: body.width, height: body.height },
    side,
    preview,
    detailBelowPreview,
    rowHeight: px(84),
    rowGap: px(8),
    rowFont: px(22),
    buttonHeight,
    headButtonWidth,
    buttonGap,
    buttonFont: px(20),
  };
}
