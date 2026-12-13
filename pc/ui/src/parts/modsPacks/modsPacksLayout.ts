import { EFormFactor } from "@/types/engine";
import type { TUiScale } from "@/types/engine";
import type { TDetailsPopupLayout, TModsPacksLayout } from "@/types/modsPacks";
import { centerBox, pageContent, splitRow, takeBottom, takeTop } from "@/engine/boxes";

const listShare = 0.6;
const phoneBandShare = 0.58;

function popupLayout({ screen, px, safeArea }: TUiScale): TDetailsPopupLayout {
  const margin = px(24);
  const pad = px(20);
  const area = {
    left: px(safeArea.left),
    top: px(safeArea.top),
    width: screen.width - px(safeArea.left + safeArea.right),
    height: screen.height - px(safeArea.top + safeArea.bottom),
  };
  const width = Math.min(px(1080), area.width - margin * 2);
  const height = area.height - margin * 2;
  const card = centerBox(area, width, height);
  const inner = { left: pad, top: pad, width: width - pad * 2, height: height - pad * 2 };
  const [body, actions] = takeBottom(inner, px(88), px(18));

  return { card, body, actions, buttonGap: px(16), buttonFont: px(22) };
}

function phoneLayout(ui: TUiScale): TModsPacksLayout {
  const { px } = ui;
  const bandHeight = px(88);
  const [band, body] = takeTop(pageContent(ui), bandHeight, px(16));
  const [tabs, actions] = splitRow(band, phoneBandShare, px(24));

  return { tabs, actions, body, list: body, side: body, tabFont: px(22), popup: popupLayout(ui) };
}

export function modsPacksLayout(ui: TUiScale): TModsPacksLayout {
  if (ui.formFactor === EFormFactor.Phone) return phoneLayout(ui);

  const { px } = ui;
  const [tabs, body] = takeTop(pageContent(ui), px(54), px(30));
  const [actions, rest] = takeTop(body, px(54), px(30));
  const [list, side] = splitRow(rest, listShare, px(32));

  return { tabs, actions, body, list, side, tabFont: px(19), popup: popupLayout(ui) };
}
