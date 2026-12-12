import type { TViewport } from "@/types/engine";
import "./damaskPattern.css";

const damaskPath = "game/blo/saveres/zelda_file_select2/w_er03.png";
const paneTexelsWide = 320;
const paneTexelsHigh = 192;
const cellTexelsWide = 256;
const texelsPerShortSide = 460;

export interface IDamaskPatternProps {
  screen: TViewport;
}

export function DamaskPattern({ screen }: IDamaskPatternProps) {
  const texelScale = Math.min(screen.width, screen.height) / texelsPerShortSide;
  const cellWidth = Math.max(1, Math.round(cellTexelsWide * texelScale));
  const cellHeight = Math.max(1, Math.round(paneTexelsHigh * texelScale));
  const imageWidth = Math.round((cellWidth * paneTexelsWide) / cellTexelsWide);
  const columns = Math.ceil(screen.width / cellWidth) + 1;
  const rows = Math.ceil(screen.height / cellHeight) + 1;
  const offsetX = Math.round((screen.width - columns * cellWidth) / 2);
  const offsetY = Math.round((screen.height - rows * cellHeight) / 2);
  const cells = Array.from({ length: columns * rows }, (_, index) => ({
    column: index % columns,
    row: Math.floor(index / columns),
  }));

  return (
    <box className="damaskPattern">
      {cells.map(({ column, row }) => (
        <box
          key={`${column}-${row}`}
          className="damaskPatternCell"
          style={{
            left: offsetX + column * cellWidth,
            top: offsetY + row * cellHeight,
            width: cellWidth,
            height: cellHeight,
          }}
        >
          <image className="damaskPatternImage" src={damaskPath} style={{ width: imageWidth, height: cellHeight }} />
        </box>
      ))}
    </box>
  );
}
