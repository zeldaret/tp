import { EMenuKey } from "@/types/input";
import { EPauseZone } from "@/types/pause";
import type { TPauseFocus, TPauseGridCell } from "@/types/pause";
import { pauseBottomItems, pauseMainItems } from "@/parts/pause/pauseItems";
import { movePauseFocus } from "./movePauseFocus";

const gridCount = pauseMainItems.length - 1;
const gridRows = Math.ceil(gridCount / 2);
const bottomRow = gridRows + 1;

function cellOf({ zone, index }: TPauseFocus): TPauseGridCell {
  if (zone === EPauseZone.Bottom) return { row: bottomRow, column: index, span: false };
  if (index === 0) return { row: 0, column: 0, span: true };

  const position = index - 1;
  return { row: 1 + Math.floor(position / 2), column: position % 2, span: position === gridCount - 1 && position % 2 === 0 };
}

function focusAt(row: number, column: number): TPauseFocus | null {
  if (row === 0) return { zone: EPauseZone.Main, index: 0 };
  if (row === bottomRow) return column < pauseBottomItems.length ? { zone: EPauseZone.Bottom, index: column } : null;

  const position = (row - 1) * 2 + column;
  return position < gridCount ? { zone: EPauseZone.Main, index: position + 1 } : null;
}

export function movePhonePauseFocus(focus: TPauseFocus, key: EMenuKey, moreCount: number): TPauseFocus {
  if (focus.zone === EPauseZone.More) return movePauseFocus(focus, key, moreCount);

  const cell = cellOf(focus);

  if (key === EMenuKey.Up || key === EMenuKey.Down) {
    const row = cell.row + (key === EMenuKey.Up ? -1 : 1);
    if (row < 0 || row > bottomRow) return focus;

    const column = cell.span ? 0 : cell.column;
    return focusAt(row, column) ?? focusAt(row, 0) ?? focus;
  }

  if (cell.span) return focus;
  if (key === EMenuKey.Left) return focusAt(cell.row, cell.column - 1) ?? focus;
  if (key === EMenuKey.Right) return focusAt(cell.row, cell.column + 1) ?? focus;

  return focus;
}
