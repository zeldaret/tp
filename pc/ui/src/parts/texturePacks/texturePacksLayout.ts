import type { TUiScale } from "@/types/engine";
import type { TBox } from "@/types/layout";
import type { TTexturePacksLayout } from "@/types/texturePacks";
import { snapBox, splitRow, takeBottom, takeTop } from "@/engine/boxes";
import { panelBody } from "@/utils/panels/panelBody";

export function texturePacksLayout(ui: TUiScale, content: TBox): TTexturePacksLayout {
  const { px } = ui;
  const buttonHeight = px(56);
  const [head, rest] = takeTop(content, px(54), px(30));
  const folderWidth = px(300);
  const folder = snapBox({ left: head.left + head.width - folderWidth, top: head.top, width: folderWidth, height: head.height });
  const [list, side] = splitRow(rest, 0.6, px(32));
  const body = panelBody(ui, list, false);
  const [preview, below] = takeTop(side, side.height * 0.34, px(18));
  const [detail, actions] = takeBottom(below, buttonHeight, px(18));

  return {
    head,
    folder,
    list,
    listBody: { left: 0, top: 0, width: body.width, height: body.height },
    side,
    preview,
    detail,
    actions,
    rowHeight: px(84),
    rowGap: px(8),
    rowFont: px(22),
    buttonHeight,
    buttonGap: px(12),
    buttonFont: px(20),
  };
}
