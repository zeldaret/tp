import type { TSetupLayout, TSetupProgress } from "@/types/setup";
import { useUiScale } from "@/hooks";
import { clamp } from "@/utils/math/clamp";
import "./setupProgress.css";

export interface ISetupProgressProps {
  width: number;
  progress: TSetupProgress;
  layout: TSetupLayout;
}

export function SetupProgress({ width, progress, layout }: ISetupProgressProps) {
  const { px } = useUiScale();
  const height = px(6);
  const marker = px(12);
  const busy = progress.value === null;
  const filled = busy ? width : Math.round(width * clamp(progress.value ?? 0, 0, 1));

  return (
    <box className="setupProgress" style={{ width }}>
      <box className="setupProgressRow" style={{ width, marginBottom: px(14) }}>
        <text key={progress.label} className="setupProgressLabel" style={{ fontSize: layout.progressFont }}>
          {progress.label}
        </text>
        {!busy && (
          <text className="setupProgressPercent" style={{ fontSize: layout.progressFont }}>
            {`${Math.round((progress.value ?? 0) * 100)}%`}
          </text>
        )}
      </box>
      <box className="setupProgressTrack" style={{ width, height, borderRadius: height }}>
        <box className={busy ? "setupProgressFill setupProgressFillBusy" : "setupProgressFill"} style={{ width: filled, height, borderRadius: height }} />
        {!busy && <box className="setupProgressMarker" style={{ left: filled - marker / 2, top: (height - marker) / 2, width: marker, height: marker }} />}
      </box>
    </box>
  );
}
