import { useUiScale } from "@/hooks";
import { formatBytes } from "@/utils/format/formatBytes";
import "./updateProgress.css";

export interface IUpdateProgressProps {
  width: number;
  height: number;
  font: number;
  received: number;
  total: number;
}

export function UpdateProgress({ width, height, font, received, total }: IUpdateProgressProps) {
  const { px } = useUiScale();
  const share = total > 0 ? Math.min(1, received / total) : 0;

  return (
    <box className="updateProgress" style={{ width }}>
      <box className="updateProgressTrack" style={{ width, height, borderRadius: height }}>
        <box className="updateProgressFill" style={{ width: Math.round(width * share), height, borderRadius: height }} />
      </box>
      <text className="updateProgressLabel" style={{ fontSize: font, marginTop: px(10) }}>
        {total > 0 ? `${formatBytes(received)} of ${formatBytes(total)}` : formatBytes(received)}
      </text>
    </box>
  );
}
