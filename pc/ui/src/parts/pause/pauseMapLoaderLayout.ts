import type { TUiScale } from "@/types/engine";
import type { TBox } from "@/types/layout";
import type { TMapLoaderLayout } from "@/types/mapLoader";
import { splitRow, takeBottom, takeTop } from "@/engine/boxes";

export function pauseMapLoaderLayout({ px }: TUiScale, body: TBox): TMapLoaderLayout {
  const [header, afterHeader] = takeTop(body, px(28), px(16));
  const [tabs, afterTabs] = takeTop(afterHeader, px(34), px(16));
  const [columns, footer] = takeBottom(afterTabs, px(56), px(10));
  const [stagesColumn, roomsColumn] = splitRow(columns, 0.38, px(14));
  const [search, stagesRest] = takeTop(stagesColumn, px(36), px(8));
  const [, roomsRest] = takeTop(roomsColumn, px(36), px(8));
  const [stagesHeader, stagesList] = takeTop(stagesRest, px(32), px(6));
  const [roomsHeader, roomsList] = takeTop(roomsRest, px(32), px(6));

  return {
    header,
    tabs,
    search,
    stages: { header: stagesHeader, list: stagesList },
    rooms: { header: roomsHeader, list: roomsList },
    footer,
  };
}
