import { useUiScale } from "@/hooks";
import "./saveSlotSkeleton.css";

export function SaveSlotSkeleton() {
  const { px } = useUiScale();
  const labelWidth = px(252);
  const labelGap = px(25);
  const barHeight = px(14);
  const barRadius = px(7);

  const row = (rowHeight: number, labelBar: number, valueBar: number) => (
    <box className="saveSlotSkeletonRow" style={{ height: px(rowHeight) }}>
      <box className="saveSlotSkeletonLabel" style={{ width: labelWidth, marginRight: labelGap }}>
        <box className="saveSlotSkeletonBar" style={{ width: px(labelBar), height: barHeight, borderRadius: barRadius }} />
      </box>
      <box className="saveSlotSkeletonBar" style={{ width: px(valueBar), height: barHeight, borderRadius: barRadius }} />
    </box>
  );

  return (
    <box className="saveSlotSkeleton">
      {row(31, 90, 370)}
      {row(27, 170, 80)}
      {row(36, 120, 280)}
      {row(38, 180, 110)}
    </box>
  );
}
