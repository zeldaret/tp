import { useUiScale } from "@/hooks";
import { clamp } from "@/utils/math/clamp";
import "./reportProgress.css";

export interface IReportProgressProps {
  width: number;
  progress: number;
}

export function ReportProgress({ width, progress }: IReportProgressProps) {
  const { px } = useUiScale();
  const height = Math.max(3, px(4));

  return (
    <box className="reportProgress" style={{ width, height, borderRadius: height }}>
      <box className="reportProgressFill" style={{ width: Math.round(width * clamp(progress, 0, 1)), height, borderRadius: height }} />
    </box>
  );
}
