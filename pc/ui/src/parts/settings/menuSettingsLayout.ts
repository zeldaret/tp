import type { TUiScale } from "@/types/engine";
import type { TMenuSettingsLayout } from "@/types/settings";
import { pageContent, snapBox } from "@/engine/boxes";
import { settingsLayout } from "./settingsLayout";

const listShare = 0.62;

export function menuSettingsLayout(ui: TUiScale): TMenuSettingsLayout {
  const content = pageContent(ui);
  const gap = ui.px(32);
  const listWidth = Math.round((content.width - gap) * listShare);
  const browser = settingsLayout(ui, content, listWidth);
  const detailLeft = browser.list.left + listWidth + gap;
  const detail = snapBox({ left: detailLeft, top: browser.list.top, width: content.left + content.width - detailLeft, height: browser.list.height });

  return { browser, detail };
}
