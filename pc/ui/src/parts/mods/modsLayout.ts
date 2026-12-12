import { EFormFactor } from "@/types/engine";
import type { TUiScale } from "@/types/engine";
import type { TBox } from "@/types/layout";
import type { TModsLayout } from "@/types/mods";
import type { TModsPacksLayout } from "@/types/modsPacks";
import { snapBox, takeTop } from "@/engine/boxes";
import { panelBody } from "@/utils/panels/panelBody";

const headButtonCount = 3;

function phoneLayout(ui: TUiScale, frame: TModsPacksLayout): TModsLayout {
  const { px } = ui;
  const { actions, list, side } = frame;
  const buttonGap = px(12);
  const body = panelBody(ui, list, false);

  return {
    content: frame.body,
    summary: actions,
    showSummary: false,
    headActions: actions,
    folder: actions,
    list,
    listBody: { left: 0, top: 0, width: body.width, height: body.height },
    side,
    detail: side,
    rowHeight: px(104),
    rowGap: px(10),
    rowFont: px(26),
    orderWidth: px(48),
    toggleWidth: px(128),
    toggleHeight: px(88),
    menuWidth: px(150),
    detailsWidth: px(150),
    clipRowText: true,
    buttonHeight: px(88),
    headButtonWidth: Math.floor((actions.width - buttonGap * (headButtonCount - 1)) / headButtonCount),
    moveButtonWidth: Math.floor((actions.width - buttonGap) / 2),
    buttonGap,
    buttonFont: px(22),
    smallFont: px(20),
  };
}

function desktopLayout(ui: TUiScale, content: TBox): TModsLayout {
  const { px } = ui;
  const buttonHeight = px(56);
  const buttonGap = px(12);
  const headButtonWidth = px(260);
  const sideGap = px(32);
  const rowHeight = px(88);

  const [head, rest] = takeTop(content, px(54), px(30));
  const headActionsWidth = headButtonWidth * headButtonCount + buttonGap * (headButtonCount - 1);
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
    showSummary: true,
    headActions,
    folder,
    list,
    listBody: { left: 0, top: 0, width: body.width, height: body.height },
    side,
    detail: side,
    rowHeight,
    rowGap: px(8),
    rowFont: px(22),
    orderWidth: px(60),
    toggleWidth: px(116),
    toggleHeight: Math.round(Math.min(px(44), rowHeight * 0.46)),
    menuWidth: px(128),
    detailsWidth: 0,
    clipRowText: false,
    buttonHeight,
    headButtonWidth,
    moveButtonWidth: headButtonWidth,
    buttonGap,
    buttonFont: px(20),
    smallFont: px(16),
  };
}

export function modsLayout(ui: TUiScale, frame: TModsPacksLayout): TModsLayout {
  return ui.formFactor === EFormFactor.Phone ? phoneLayout(ui, frame) : desktopLayout(ui, frame.body);
}
