import { EReportPhase } from "@/types/report";
import type { TCrashLayout } from "@/types/report";
import { useUiScale } from "@/hooks";
import { ReportCrest } from "@/parts/report/ReportCrest";
import { ReportProgress } from "@/parts/report/ReportProgress";
import { crashTitles } from "./crashText";
import "./crashHeadline.css";

const progressShare = 0.55;

export interface ICrashHeadlineProps {
  layout: TCrashLayout;
  phase: EReportPhase;
  progress: number;
  question: string;
  note: string;
}

export function CrashHeadline({ layout, phase, progress, question, note }: ICrashHeadlineProps) {
  const { px } = useUiScale();
  const { column, crestSize, titleGap, titleFont, questionFont, summaryFont } = layout;

  return (
    <box className="crashHeadline" style={{ width: column.width }}>
      <ReportCrest size={crestSize} broken={phase !== EReportPhase.Sent} />
      <text className="crashHeadlineTitle" style={{ fontSize: titleFont, marginTop: titleGap }}>
        {crashTitles[phase]}
      </text>
      <text className="crashHeadlineQuestion" style={{ fontSize: questionFont, width: column.width, marginTop: Math.round(titleGap / 2) }}>
        {question}
      </text>
      {phase === EReportPhase.Sending ? (
        <box className="crashHeadlineProgress" style={{ marginTop: px(32) }}>
          <ReportProgress width={Math.round(column.width * progressShare)} progress={progress} />
        </box>
      ) : (
        <text
          className="crashHeadlineNote"
          style={{ fontSize: summaryFont, width: column.width, lineHeight: `${Math.round(summaryFont * 1.45)}px`, marginTop: Math.round(titleGap / 2) }}
        >
          {note}
        </text>
      )}
    </box>
  );
}
