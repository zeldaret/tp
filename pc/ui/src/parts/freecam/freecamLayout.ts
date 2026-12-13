import { EFormFactor } from "@/types/engine";
import type { TUiScale } from "@/types/engine";
import type { TFreecamLayout } from "@/types/freecam";
import { panelBody } from "@/utils/panels/panelBody";
import { panelPadding } from "@/utils/panels/panelPadding";

function desktopFreecam(ui: TUiScale, rowCount: number): TFreecamLayout {
  const { px } = ui;
  const rowHeight = px(40);
  const rowGap = px(4);
  const bleed = px(16);
  const textHeight = px(26);
  const width = px(460);
  const listHeight = rowCount * rowHeight + (rowCount - 1) * rowGap + bleed * 2;
  const pad = panelPadding(ui, true);
  const height = pad.top + textHeight + listHeight + textHeight + pad.pad;
  const panel = { left: px(24), top: px(40), width, height };
  const body = panelBody(ui, panel, true);

  return {
    panel,
    list: { left: 0, top: textHeight, width: body.width, height: listHeight },
    rowHeight,
    rowGap,
    rowFont: px(17),
    positionFont: px(17),
    hintFont: px(15),
    hintTop: textHeight + listHeight + px(6),
    actions: null,
    actionGap: 0,
    actionFont: 0,
    settingsButton: null,
    settingsFont: 0,
  };
}

function phoneFreecam(ui: TUiScale, rowCount: number, interactive: boolean): TFreecamLayout {
  const { screen, px, safeArea } = ui;
  const rowHeight = interactive ? px(88) : px(48);
  const rowGap = interactive ? px(6) : px(4);
  const bleed = px(16);
  const textHeight = px(34);
  const buttonHeight = px(88);
  const buttonGap = px(16);
  const footerHeight = interactive ? textHeight + buttonGap + buttonHeight : buttonGap + buttonHeight;
  const width = interactive ? px(640) : px(580);
  const left = px(safeArea.left + 24);
  const top = px(safeArea.top + 24);
  const maxHeight = screen.height - top - px(safeArea.bottom + 24);
  const pad = panelPadding(ui, true);
  const fixedHeight = pad.top + textHeight + footerHeight + pad.pad;
  const naturalListHeight = rowCount * rowHeight + (rowCount - 1) * rowGap + bleed * 2;
  const listHeight = Math.min(naturalListHeight, maxHeight - fixedHeight);
  const panel = { left, top, width, height: fixedHeight + listHeight };
  const body = panelBody(ui, panel, true);
  const hintTop = textHeight + listHeight + px(6);

  return {
    panel,
    list: { left: 0, top: textHeight, width: body.width, height: listHeight },
    rowHeight,
    rowGap,
    rowFont: interactive ? px(22) : px(20),
    positionFont: px(20),
    hintFont: px(20),
    hintTop,
    actions: interactive ? { left: 0, top: textHeight * 2 + listHeight + buttonGap, width: body.width, height: buttonHeight } : null,
    actionGap: px(16),
    actionFont: px(24),
    settingsButton: interactive ? null : { left: 0, top: textHeight + listHeight + buttonGap, width: px(260), height: buttonHeight },
    settingsFont: px(24),
  };
}

export function freecamLayout(ui: TUiScale, rowCount: number, interactive: boolean): TFreecamLayout {
  return ui.formFactor === EFormFactor.Phone ? phoneFreecam(ui, rowCount, interactive) : desktopFreecam(ui, rowCount);
}
