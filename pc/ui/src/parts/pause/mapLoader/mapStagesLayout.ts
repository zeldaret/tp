import type { TUiScale } from "@/types/engine";
import type { TBox } from "@/types/layout";
import type { TMapStagesLayout } from "@/types/mapLoader";
import { splitRow, takeTop } from "@/engine/boxes";

export function mapStagesLayout({ px }: TUiScale, body: TBox, headerHeight: number): TMapStagesLayout {
  const gap = px(24);
  const [stagesColumn, roomsColumn] = splitRow(body, 0.45, gap);
  const [search, stages] = takeTop(stagesColumn, px(46), px(10));
  const [roomsHeader, rooms] = takeTop(roomsColumn, headerHeight, px(4));

  return { search, stages, roomsHeader, rooms };
}
