import type { TUiScale } from "@/types/engine";
import type { TBox } from "@/types/layout";
import { panelPadding } from "./panelPadding";

export function panelBody(ui: TUiScale, box: TBox, titled: boolean): TBox {
  const { pad, top } = panelPadding(ui, titled);

  return { left: pad, top, width: box.width - pad * 2, height: box.height - top - pad };
}
