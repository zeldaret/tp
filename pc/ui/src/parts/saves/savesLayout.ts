import { EFormFactor } from "@/types/engine";
import type { TUiScale } from "@/types/engine";
import type { TSavesLayout } from "@/types/saves";
import { centerBox, pageContent, snapBox, takeBottom, takeTop } from "@/engine/boxes";

function desktopSaves(ui: TUiScale): TSavesLayout {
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
    rail: null,
    logCard,
    logDetail,
    logActions,
    logActionsStacked: false,
    picker,
    pickerRowHeight: px(66),
    pickerRowFont: px(23),
    pickerRowGap: px(8),
    pickerToolHeight: px(50),
    pickerToolGap: px(20),
    emptyButtonWidth: px(280),
    emptyGap: px(32),
    toolGap: px(28),
    buttonHeight,
    buttonWidth: px(250),
    barFont: px(24),
    buttonFont: px(21),
    bodyFont: px(21),
    smallFont: px(16),
  };
}

function phoneSaves(ui: TUiScale): TSavesLayout {
  const { screen, px, safeArea } = ui;
  const content = pageContent(ui);
  const columnGap = px(24);
  const gap = px(14);
  const buttonHeight = px(88);
  const railWidth = px(380);
  const actionsWidth = px(300);

  const slotHeight = Math.round(Math.min(px(170), (content.height - gap * 2) / 3));
  const stackHeight = slotHeight * 3 + gap * 2;
  const top = Math.round(content.top + (content.height - stackHeight) / 2);
  const slotsLeft = content.left + railWidth + columnGap;
  const slotsWidth = content.left + content.width - slotsLeft;
  const slots = [0, 1, 2].map((index) =>
    snapBox({ left: slotsLeft, top: top + index * (slotHeight + gap), width: slotsWidth, height: slotHeight }),
  );

  const railColumn = { left: content.left, top, width: railWidth, height: stackHeight };
  const toolsHeight = buttonHeight * 3 + gap * 2;
  const [railTop, tools] = takeBottom(railColumn, toolsHeight, gap);
  const [card, switcher] = takeBottom(railTop, buttonHeight, gap);

  const logLeftWidth = content.width - actionsWidth - columnGap;
  const logLeft = { left: content.left, top: content.top, width: logLeftWidth, height: content.height };
  const [logCard, logDetail] = takeTop(logLeft, slotHeight, gap);
  const logActions = { left: content.left + logLeftWidth + columnGap, top: content.top, width: actionsWidth, height: content.height };

  const pickerWidth = Math.min(content.width, px(860));
  const pickerTop = px(safeArea.top + 32);
  const pickerHeight = screen.height - pickerTop - px(safeArea.bottom + 32);
  const picker = snapBox({ left: (screen.width - pickerWidth) / 2, top: pickerTop, width: pickerWidth, height: pickerHeight });

  return {
    content,
    fileBar: card,
    slots,
    footer: tools,
    rail: { card, switcher, tools, detailFont: px(20), countFont: px(24), arrowSize: px(48) },
    logCard,
    logDetail,
    logActions,
    logActionsStacked: true,
    picker,
    pickerRowHeight: buttonHeight,
    pickerRowFont: px(24),
    pickerRowGap: px(10),
    pickerToolHeight: buttonHeight,
    pickerToolGap: px(20),
    emptyButtonWidth: px(320),
    emptyGap: px(24),
    toolGap: gap,
    buttonHeight,
    buttonWidth: actionsWidth,
    barFont: px(26),
    buttonFont: px(24),
    bodyFont: px(22),
    smallFont: px(20),
  };
}

export function savesLayout(ui: TUiScale): TSavesLayout {
  return ui.formFactor === EFormFactor.Phone ? phoneSaves(ui) : desktopSaves(ui);
}
