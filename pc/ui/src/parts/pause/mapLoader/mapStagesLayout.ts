import type { TUiScale } from "@/types/engine";
import type { TMapLoaderLayout, TMapStagesLayout } from "@/types/mapLoader";
import { splitRow, takeTop } from "@/engine/boxes";

export function mapStagesLayout({ px }: TUiScale, layout: TMapLoaderLayout): TMapStagesLayout {
  const gap = px(24);
  const [stagesColumn, roomsColumn] = splitRow(layout.body, 0.45, gap);
  const [search, stages] = takeTop(stagesColumn, layout.searchHeight, px(10));
  const [roomsHeader, rooms] = takeTop(roomsColumn, layout.headerHeight, px(4));

  return { search, stages, roomsHeader, rooms };
}
