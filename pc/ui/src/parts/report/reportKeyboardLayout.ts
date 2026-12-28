import { EFormFactor } from "@/types/engine";
import type { TUiScale } from "@/types/engine";
import type { TReportKeyboardLayout } from "@/types/report";
import { centerBox, takeTop } from "@/engine/boxes";
import { panelBody } from "@/utils/panels/panelBody";
import { panelPadding } from "@/utils/panels/panelPadding";
import { reportKeys, reportKeyUnits } from "./reportKeys";

export function reportKeyboardLayout(ui: TUiScale): TReportKeyboardLayout {
  const { screen, px } = ui;
  const phone = ui.formFactor === EFormFactor.Phone;
  const keyHeight = px(phone ? 60 : 56);
  const keyGap = px(phone ? 8 : 10);
  const textHeight = px(phone ? 92 : 124);
  const textGap = px(18);
  const keyboardHeight = reportKeys.length * keyHeight + (reportKeys.length - 1) * keyGap;
  const { pad, top } = panelPadding(ui, true);
  const panel = centerBox(
    { left: 0, top: 0, width: screen.width, height: screen.height },
    Math.min(screen.width - px(40), px(960)),
    textHeight + textGap + keyboardHeight + top + pad,
  );
  const body = panelBody(ui, panel, true);
  const [text, keyboard] = takeTop({ left: 0, top: 0, width: body.width, height: body.height }, textHeight, textGap);

  return {
    panel,
    text,
    keyboard,
    keyHeight,
    keyGap,
    keyUnit: (keyboard.width + keyGap) / reportKeyUnits,
    keyRadius: px(8),
    keyFont: px(phone ? 26 : 22),
    textFont: px(phone ? 24 : 22),
  };
}
