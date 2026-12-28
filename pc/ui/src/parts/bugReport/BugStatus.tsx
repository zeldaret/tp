import { EReportPhase } from "@/types/report";
import type { TBugReportLayout, TReportButton, TReportState } from "@/types/report";
import { useUiScale } from "@/hooks";
import { ReportButtons } from "@/parts/report/ReportButtons";
import { ReportCrest } from "@/parts/report/ReportCrest";
import { ReportProgress } from "@/parts/report/ReportProgress";
import { keptNote } from "@/parts/report/keptNote";
import { joinFacts } from "@/utils/report/joinFacts";
import { bugStatusTitles } from "./bugStatusTitles";
import "./bugStatus.css";

export interface IBugStatusProps {
  layout: TBugReportLayout;
  state: TReportState;
  buttons: readonly TReportButton[];
  focus: number;
  onFocus: (index: number) => void;
}

export function BugStatus({ layout, state, buttons, focus, onFocus }: IBugStatusProps) {
  const { px } = useUiScale();
  const { status, font, crestSize, buttonFont, statusButtonWidth, statusButtonHeight } = layout;
  const failed = state.phase === EReportPhase.Failed;
  const note = failed ? joinFacts([state.error, keptNote]) : joinFacts([state.reportId]);

  return (
    <box className="bugStatus" style={status}>
      <ReportCrest size={crestSize} broken={failed} />
      <text className="bugStatusTitle" style={{ fontSize: Math.round(font * 1.6), marginTop: px(28) }}>
        {bugStatusTitles[state.phase]}
      </text>
      {state.phase === EReportPhase.Sending ? (
        <box className="bugStatusProgress" style={{ marginTop: px(30) }}>
          <ReportProgress width={px(440)} progress={state.progress} />
        </box>
      ) : (
        <text className="bugStatusNote" style={{ fontSize: font, width: Math.min(status.width, px(860)), lineHeight: `${Math.round(font * 1.45)}px`, marginTop: px(12) }}>
          {note}
        </text>
      )}
      <box className="bugStatusButtons" style={{ marginTop: px(36) }}>
        <ReportButtons buttons={buttons} width={statusButtonWidth} height={statusButtonHeight} font={buttonFont} focus={focus} onFocus={onFocus} />
      </box>
    </box>
  );
}
