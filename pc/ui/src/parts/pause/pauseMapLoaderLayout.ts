import type { TUiScale } from "@/types/engine";
import type { TBox } from "@/types/layout";
import { snapBox, takeBottom, takeTop, splitRow } from "@/engine/boxes";

export type TPauseMapLoaderLayout = {
  header: TBox;
  headerRule: TBox;
  tabs: TBox;
  search: TBox;
  footer: TBox;
  footerRule: TBox;
  footerRow: TBox;
  footerBtnHeight: number;
  footerStepSize: number;
  stagesHeader: TBox;
  stagesList: TBox;
  roomsHeader: TBox;
  roomsList: TBox;
};

export function pauseMapLoaderLayout(ui: TUiScale, body: TBox): TPauseMapLoaderLayout {
  const { px } = ui;
  const footerBtnHeight = px(30);
  const footerStepSize = px(22);
  const footerHeight = px(56);

  const [header, afterHeader] = takeTop(body, px(28), px(16));
  const headerRule = snapBox({
    left: header.left,
    top: header.top + header.height + px(7),
    width: header.width,
    height: 1,
  });

  const [tabs, afterTabs] = takeTop(afterHeader, px(34), px(16));
  const [columns, footer] = takeBottom(afterTabs, footerHeight, px(10));
  const [stagesCol, roomsCol] = splitRow(columns, 0.38, px(14));
  const [search, stagesRest] = takeTop(stagesCol, px(36), px(8));
  const [, roomsRest] = takeTop(roomsCol, px(36), px(8));
  const [stagesHeader, stagesList] = takeTop(stagesRest, px(32), px(6));
  const [roomsHeader, roomsList] = takeTop(roomsRest, px(32), px(6));

  const footerRule = snapBox({ left: footer.left, top: footer.top, width: footer.width, height: 1 });
  const footerRow = snapBox({
    left: footer.left,
    top: footer.top + Math.round((footer.height - footerBtnHeight) / 2),
    width: footer.width,
    height: footerBtnHeight,
  });

  return {
    header,
    headerRule,
    tabs,
    search,
    footer,
    footerRule,
    footerRow,
    footerBtnHeight,
    footerStepSize,
    stagesHeader,
    stagesList,
    roomsHeader,
    roomsList,
  };
}
