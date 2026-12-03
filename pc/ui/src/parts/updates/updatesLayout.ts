import type { TUiScale } from "@/types/engine";
import type { TUpdatesLayout } from "@/types/updates";
import { pageContent, splitRow } from "@/engine/boxes";

export function updatesLayout(ui: TUiScale): TUpdatesLayout {
  const { px } = ui;
  const [status, changelog] = splitRow(pageContent(ui), 0.42, px(32));

  return {
    status,
    changelog,
    buttonWidth: px(240),
    buttonHeight: px(56),
    buttonGap: px(14),
    buttonFont: px(20),
    titleFont: px(34),
    font: px(20),
    barHeight: px(10),
    entryGap: px(28),
  };
}
