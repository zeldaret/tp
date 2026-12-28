import { EFormFactor } from "@/types/engine";
import type { TUiScale } from "@/types/engine";
import type { TBugReportLayout } from "@/types/report";
import { centerBox, pageContent, splitRow, takeBottom, takeTop } from "@/engine/boxes";

const screenshotAspect = 16 / 9;

export function bugReportLayout(ui: TUiScale, hasScreenshot: boolean): TBugReportLayout {
  const { px } = ui;
  const phone = ui.formFactor === EFormFactor.Phone;
  const page = pageContent(ui);
  const content = centerBox(page, Math.min(page.width, px(1500)), Math.min(page.height, px(680)));
  const gap = px(phone ? 12 : 16);
  const fieldHeight = px(phone ? 64 : 62);
  const checkHeight = px(phone ? 54 : 48);

  const [categories, below] = takeTop(content, px(phone ? 54 : 48), px(phone ? 10 : 30));
  const [form, side] = splitRow(below, 0.63, px(phone ? 32 : 64));
  const [title, belowTitle] = takeTop(form, fieldHeight, gap);
  const [description, contact] = takeBottom(belowTitle, fieldHeight, gap);

  const [upperSide, send] = takeBottom(side, px(phone ? 72 : 70), gap);
  const screenshotHeight = Math.min(Math.round(side.width / screenshotAspect), px(phone ? 168 : 292));
  const [screenshotRow, belowScreenshot] = hasScreenshot ? takeTop(upperSide, screenshotHeight, px(phone ? 6 : 14)) : takeTop(upperSide, 0, 0);
  const [screenshotCheck, belowCheck] = hasScreenshot ? takeTop(belowScreenshot, checkHeight, 0) : takeTop(belowScreenshot, 0, 0);
  const [logCheck, facts] = takeTop(belowCheck, checkHeight, px(phone ? 4 : 16));

  return {
    categories,
    title,
    description,
    contact,
    screenshot: { ...screenshotRow, width: Math.round(screenshotRow.height * screenshotAspect) },
    screenshotCheck,
    logCheck,
    facts,
    send,
    status: content,
    font: px(phone ? 24 : 21),
    factsFont: px(phone ? 18 : 17),
    buttonFont: px(phone ? 28 : 25),
    statusButtonWidth: px(320),
    statusButtonHeight: px(phone ? 76 : 70),
    crestSize: px(phone ? 130 : 170),
  };
}
