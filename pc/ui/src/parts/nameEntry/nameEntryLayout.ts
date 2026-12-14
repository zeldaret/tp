import { EFormFactor } from "@/types/engine";
import type { TUiScale } from "@/types/engine";
import { ENameField } from "@/types/nameEntry";
import type { TNameEntryLayout } from "@/types/nameEntry";
import type { TBox } from "@/types/layout";
import { centerBox, takeBottom, takeTop } from "@/engine/boxes";
import { panelBody } from "@/utils/panels/panelBody";
import { panelPadding } from "@/utils/panels/panelPadding";
import { keyboardUnits, nameKeys } from "./nameKeys";

const keyRows = nameKeys.length;
const hiddenField: TBox = { left: 0, top: 0, width: 0, height: 0 };

function fieldBoxes(row: TBox, shown: readonly ENameField[], gap: number): Record<ENameField, TBox> {
  const width = Math.round((row.width - gap * (shown.length - 1)) / shown.length);
  const boxes: Record<ENameField, TBox> = {
    [ENameField.Hero]: hiddenField,
    [ENameField.Horse]: hiddenField,
    [ENameField.File]: hiddenField,
  };
  shown.forEach((field, index) => {
    boxes[field] = { left: row.left + index * (width + gap), top: row.top, width, height: row.height };
  });

  return boxes;
}

function desktopNameEntry(ui: TUiScale, shown: readonly ENameField[]): TNameEntryLayout {
  const { screen, px } = ui;
  const keyHeight = px(54);
  const keyGap = px(10);
  const fieldHeight = px(92);
  const legendHeight = px(34);
  const sectionGap = px(22);
  const keyboardHeight = keyRows * keyHeight + (keyRows - 1) * keyGap;

  const panelWidth = Math.min(screen.width - px(40), px(860));
  const bodyHeight = fieldHeight + sectionGap + keyboardHeight + sectionGap + legendHeight;
  const { pad, top } = panelPadding(ui, true);
  const panelHeight = Math.min(screen.height - px(40), bodyHeight + top + pad);
  const panel = centerBox({ left: 0, top: 0, width: screen.width, height: screen.height }, panelWidth, panelHeight);

  const body = panelBody(ui, panel, true);
  const area = { left: 0, top: 0, width: body.width, height: body.height };
  const [fieldRow, belowFields] = takeTop(area, fieldHeight, sectionGap);
  const [keyboard, legend] = takeBottom(belowFields, legendHeight, sectionGap);
  const fields = fieldBoxes(fieldRow, shown, px(24));

  return {
    panel,
    fields,
    keyboard,
    legend,
    hint: null,
    actions: null,
    showLegend: true,
    showKeyboard: true,
    focusOnSelect: true,
    keyHeight,
    keyGap,
    keyUnit: (keyboard.width + keyGap) / keyboardUnits,
    keyRadius: px(8),
    fieldLabelFont: px(15),
    fieldFont: px(30),
    keyFont: px(22),
    legendFont: px(18),
    hintFont: px(16),
    actionWidth: 0,
    actionHeight: 0,
    actionFont: px(18),
    glyph: px(26),
  };
}

function phoneNameEntry(ui: TUiScale, shown: readonly ENameField[]): TNameEntryLayout {
  const { screen, px, safeArea } = ui;
  const fieldHeight = px(128);
  const fieldGap = px(24);
  const hintHeight = px(32);
  const actionHeight = px(84);
  const actionWidth = px(260);
  const sectionGap = px(20);
  const { pad, top } = panelPadding(ui, true);

  const areaLeft = px(40 + safeArea.left);
  const areaTop = px(24 + safeArea.top);
  const areaWidth = screen.width - areaLeft - px(40 + safeArea.right);
  const bodyHeight = fieldHeight + sectionGap + hintHeight + sectionGap + actionHeight;
  const panelWidth = Math.min(areaWidth, px(1200));
  const panel = {
    left: areaLeft + Math.round((areaWidth - panelWidth) / 2),
    top: areaTop,
    width: panelWidth,
    height: bodyHeight + top + pad,
  };

  const body = panelBody(ui, panel, true);
  const area = { left: 0, top: 0, width: body.width, height: body.height };
  const [fieldRow, belowFields] = takeTop(area, fieldHeight, sectionGap);
  const [hint, actions] = takeTop(belowFields, hintHeight, sectionGap);

  return {
    panel,
    fields: fieldBoxes(fieldRow, shown, fieldGap),
    keyboard: { left: 0, top: 0, width: 0, height: 0 },
    legend: { left: 0, top: 0, width: 0, height: 0 },
    hint,
    actions,
    showLegend: false,
    showKeyboard: false,
    focusOnSelect: true,
    keyHeight: 0,
    keyGap: 0,
    keyUnit: 0,
    keyRadius: px(10),
    fieldLabelFont: px(18),
    fieldFont: px(36),
    keyFont: px(26),
    legendFont: px(22),
    hintFont: px(20),
    actionWidth,
    actionHeight,
    actionFont: px(28),
    glyph: px(30),
  };
}

export function nameEntryLayout(ui: TUiScale, shown: readonly ENameField[]): TNameEntryLayout {
  return ui.formFactor === EFormFactor.Phone ? phoneNameEntry(ui, shown) : desktopNameEntry(ui, shown);
}
