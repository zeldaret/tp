import type { TUiScale } from "@/types/engine";
import type { TBox } from "@/types/layout";
import type { TThemesLayout } from "@/types/themes";
import { splitRow, takeTop } from "@/engine/boxes";
import { panelBody } from "@/utils/panels/panelBody";

export function themesLayout(ui: TUiScale, content: TBox): TThemesLayout {
  const { px } = ui;
  const [list, side] = splitRow(content, 0.6, px(32));
  const [preview, detail] = takeTop(side, Math.round(side.height * 0.38), px(18));
  const body = panelBody(ui, list, false);

  return {
    list,
    listBody: { left: 0, top: 0, width: body.width, height: body.height },
    preview,
    detail,
    rowHeight: px(66),
    rowFont: px(23),
    rowGap: px(8),
  };
}
