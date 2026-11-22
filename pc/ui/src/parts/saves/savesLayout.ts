import type { TUiScale } from "@/types/engine";
import type { TSavesLayout } from "@/types/saves";
import { centerBox, pageContent, snapBox, takeBottom, takeTop } from "@/engine/boxes";

export function savesLayout(ui: TUiScale): TSavesLayout {
  const { screen, px } = ui;
  const content = pageContent(ui);
  const columnWidth = Math.min(content.width, px(1040));
  const barHeight = px(56);
  const gap = px(22);
  const slotGap = px(16);
  const footerHeight = px(46);
  const buttonHeight = px(52);

  const spare = content.height - barHeight - gap - footerHeight - gap - slotGap * 2;
  const slotHeight = Math.round(Math.min(px(150), spare / 3));
  const stackHeight = barHeight + gap + slotHeight * 3 + slotGap * 2 + gap + footerHeight;
  const stack = centerBox(content, columnWidth, stackHeight);
  const [fileBar, below] = takeTop(stack, barHeight, gap);
  const slots = [0, 1, 2].map((i) =>
    snapBox({ left: below.left, top: below.top + i * (slotHeight + slotGap), width: below.width, height: slotHeight }),
  );
  const footer = snapBox({ left: stack.left, top: stack.top + stack.height - footerHeight, width: stack.width, height: footerHeight });

  const detailHeight = Math.round(Math.min(content.height - slotHeight - buttonHeight - gap * 2, px(450)));
  const logColumn = centerBox(content, columnWidth, slotHeight + detailHeight + buttonHeight + gap * 2);
  const [logCard, logRest] = takeTop(logColumn, slotHeight, gap);
  const [logDetail, logActions] = takeBottom(logRest, buttonHeight, gap);

  const pickerWidth = Math.min(content.width, px(820));
  const pickerHeight = Math.min(content.height, px(560));
  const picker = centerBox({ left: 0, top: 0, width: screen.width, height: screen.height }, pickerWidth, pickerHeight);

  return {
    content,
    fileBar,
    slots,
    footer,
    logCard,
    logDetail,
    logActions,
    picker,
    buttonHeight,
    buttonWidth: px(250),
    barFont: px(24),
    buttonFont: px(21),
    bodyFont: px(21),
    smallFont: px(16),
  };
}
