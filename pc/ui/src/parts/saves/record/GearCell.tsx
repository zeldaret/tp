import type { EGear } from "@/types/saves";
import { useUiScale } from "@/hooks";
import { ConcaveFrame } from "@/components/panels/ConcaveFrame";
import { ItemIcon } from "@/components/saves/ItemIcon";
import "./gearCell.css";

export interface IGearCellProps {
  gear: EGear | null;
  size: number;
  delay: number;
}

export function GearCell({ gear, size, delay }: IGearCellProps) {
  const { px } = useUiScale();

  return (
    <box className="gearCell" style={{ width: size, height: size, animationDelay: `${delay}ms` }}>
      <ConcaveFrame width={size} height={size} radius={px(10)} fill="#050505" stroke="#b3ad9c" strokeWidth={2} />
      {gear && <ItemIcon item={gear} size={Math.round(size * 0.86)} />}
    </box>
  );
}
