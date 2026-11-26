import type { TUiScale } from "@/types/engine";
import type { TBox } from "@/types/layout";
import type { TMapCutscenesLayout } from "@/types/mapLoader";
import { takeTop } from "@/engine/boxes";

export function mapCutscenesLayout({ px }: TUiScale, body: TBox): TMapCutscenesLayout {
  const [searchRow, list] = takeTop(body, px(46), px(10));

  return { search: { ...searchRow, width: Math.round(body.width * 0.4) }, list };
}
