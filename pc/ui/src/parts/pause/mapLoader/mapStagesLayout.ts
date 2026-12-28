import type { TUiScale } from "@/types/engine";
import type { TMapLoaderLayout, TMapStagesLayout } from "@/types/mapLoader";
import { splitRow, takeBottom, takeTop } from "@/engine/boxes";

export function mapStagesLayout({ px }: TUiScale, layout: TMapLoaderLayout): TMapStagesLayout {
  const gap = px(24);
  const [stagesColumn, rightColumn] = splitRow(layout.body, 0.45, gap);
  const [search, stages] = takeTop(stagesColumn, layout.searchHeight, px(10));
  const layersHeight = Math.round(rightColumn.height * 0.42);
  const [roomsSection, layersSection] = takeBottom(rightColumn, layersHeight, px(12));
  const [roomsHeader, rooms] = takeTop(roomsSection, layout.headerHeight, px(4));
  const [layersHeader, layers] = takeTop(layersSection, layout.headerHeight, px(4));

  return { search, stages, roomsHeader, rooms, layersHeader, layers };
}
