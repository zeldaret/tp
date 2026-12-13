import type { TUiScale } from "@/types/engine";
import type { TBox } from "@/types/layout";
import { pageFrameLayout } from "@/components/page/pageFrameLayout";

export function pageContent(ui: TUiScale): TBox {
  return pageFrameLayout(ui).content;
}
