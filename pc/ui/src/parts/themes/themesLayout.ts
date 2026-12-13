import { EFormFactor } from "@/types/engine";
import type { TUiScale } from "@/types/engine";
import type { TBox } from "@/types/layout";
import type { TModsPacksLayout } from "@/types/modsPacks";
import type { TThemesLayout } from "@/types/themes";
import { snapBox, splitRow, takeTop } from "@/engine/boxes";
import { panelBody } from "@/utils/panels/panelBody";

function phoneLayout(ui: TUiScale, frame: TModsPacksLayout): TThemesLayout {
  const { px } = ui;
  const { actions, list, side } = frame;
  const buttonGap = px(12);
  const [preview, detail] = takeTop(side, Math.round(side.height * 0.42), px(14));
  const [popupPreview, popupDetail] = splitRow(frame.popup.body, 0.46, px(20));
  const body = panelBody(ui, list, false);

  return {
    head: actions,
    headActions: actions,
    summary: actions,
    showSummary: false,
    list,
    listBody: { left: 0, top: 0, width: body.width, height: body.height },
    preview,
    detail,
    popupPreview,
    popupDetail,
    rowHeight: px(104),
    rowFont: px(26),
    rowGap: px(10),
    detailsWidth: px(150),
    buttonHeight: px(88),
    headButtonWidth: Math.floor((actions.width - buttonGap) / 2),
    buttonGap,
    buttonFont: px(22),
  };
}

function desktopLayout(ui: TUiScale, content: TBox, popup: TBox): TThemesLayout {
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
    showSummary: true,
    list,
    listBody: { left: 0, top: 0, width: body.width, height: body.height },
    preview,
    detail,
    popupPreview: popup,
    popupDetail: popup,
    rowHeight: px(66),
    rowFont: px(23),
    rowGap: px(8),
    detailsWidth: 0,
    buttonHeight,
    headButtonWidth,
    buttonGap,
    buttonFont: px(20),
  };
}

export function themesLayout(ui: TUiScale, frame: TModsPacksLayout): TThemesLayout {
  return ui.formFactor === EFormFactor.Phone ? phoneLayout(ui, frame) : desktopLayout(ui, frame.body, frame.popup.body);
}
