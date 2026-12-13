import type { TUiScale } from "@/types/engine";
import type { TMapCutscenesLayout, TMapLoaderLayout } from "@/types/mapLoader";
import { takeTop } from "@/engine/boxes";

export function mapCutscenesLayout({ px }: TUiScale, layout: TMapLoaderLayout): TMapCutscenesLayout {
  const { body } = layout;
  const [searchRow, list] = takeTop(body, layout.searchHeight, px(10));

  return { search: { ...searchRow, width: Math.round(body.width * layout.searchShare) }, list };
}
