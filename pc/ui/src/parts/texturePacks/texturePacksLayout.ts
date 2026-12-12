import { EFormFactor } from "@/types/engine";
import type { TUiScale } from "@/types/engine";
import type { TBox } from "@/types/layout";
import type { TModsPacksLayout } from "@/types/modsPacks";
import type { TTexturePacksLayout } from "@/types/texturePacks";
import { snapBox, splitRow, takeTop } from "@/engine/boxes";
import { panelBody } from "@/utils/panels/panelBody";

function phoneLayout(ui: TUiScale, frame: TModsPacksLayout): TTexturePacksLayout {
  const { px } = ui;
  const { actions, list, side } = frame;
  const buttonGap = px(12);
  const body = panelBody(ui, list, false);
  const [preview, detailBelowPreview] = takeTop(side, side.height * 0.42, px(14));
  const [popupPreview, popupDetail] = splitRow(frame.popup.body, 0.46, px(20));

  return {
    head: actions,
    showSummary: false,
    headActions: actions,
    list,
    listBody: { left: 0, top: 0, width: body.width, height: body.height },
    side,
    preview,
    detailBelowPreview,
    popupPreview,
    popupDetail,
    rowHeight: px(104),
    rowGap: px(10),
    rowFont: px(26),
    toggleWidth: px(128),
    toggleHeight: px(88),
    detailsWidth: px(150),
    clipRowText: true,
    buttonHeight: px(88),
    headButtonWidth: Math.floor((actions.width - buttonGap) / 2),
    buttonGap,
    buttonFont: px(22),
  };
}

function desktopLayout(ui: TUiScale, content: TBox, popup: TBox): TTexturePacksLayout {
  const { px } = ui;
  const buttonHeight = px(56);
  const buttonGap = px(12);
  const headButtonWidth = px(260);
  const rowHeight = px(84);
  const [head, rest] = takeTop(content, px(54), px(30));
  const headActionsWidth = headButtonWidth * 2 + buttonGap;
  const headActions = snapBox({ left: head.left + head.width - headActionsWidth, top: head.top, width: headActionsWidth, height: head.height });
  const [list, side] = splitRow(rest, 0.6, px(32));
  const body = panelBody(ui, list, false);
  const [preview, detailBelowPreview] = takeTop(side, side.height * 0.34, px(18));

  return {
    head,
    showSummary: true,
    headActions,
    list,
    listBody: { left: 0, top: 0, width: body.width, height: body.height },
    side,
    preview,
    detailBelowPreview,
    popupPreview: popup,
    popupDetail: popup,
    rowHeight,
    rowGap: px(8),
    rowFont: px(22),
    toggleWidth: px(116),
    toggleHeight: Math.round(Math.min(px(44), rowHeight * 0.5)),
    detailsWidth: 0,
    clipRowText: false,
    buttonHeight,
    headButtonWidth,
    buttonGap,
    buttonFont: px(20),
  };
}

export function texturePacksLayout(ui: TUiScale, frame: TModsPacksLayout): TTexturePacksLayout {
  return ui.formFactor === EFormFactor.Phone ? phoneLayout(ui, frame) : desktopLayout(ui, frame.body, frame.popup.body);
}
