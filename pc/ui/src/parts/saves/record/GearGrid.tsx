import type { TSaveSlot } from "@/types/saves";
import { gearRows } from "@/utils/saves/gearRows";
import { GearCell } from "./GearCell";
import "./gearGrid.css";

export interface IGearGridProps {
  slot: TSaveSlot;
  cell: number;
  gap: number;
}

export function GearGrid({ slot, cell, gap }: IGearGridProps) {
  return (
    <box className="gearGrid">
      {gearRows(slot).map((row, r) => (
        <box key={r} className="gearGridRow" style={{ marginTop: r === 0 ? 0 : gap }}>
          {row.map((entry, c) => (
            <box key={c} style={{ marginLeft: c === 0 ? 0 : gap }}>
              <GearCell gear={entry} size={cell} delay={(r * 3 + c) * 45} />
            </box>
          ))}
        </box>
      ))}
    </box>
  );
}
