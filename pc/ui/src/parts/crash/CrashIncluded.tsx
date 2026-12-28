import type { TCrashCheck, TCrashLayout } from "@/types/report";
import { useUiScale } from "@/hooks";
import { CheckRow } from "@/parts/firstRun/CheckRow";
import { dumpNote, includedNote } from "./crashText";
import "./crashIncluded.css";

export interface ICrashIncludedProps {
  layout: TCrashLayout;
  checks: readonly TCrashCheck[];
  hasDump: boolean;
  focus: number | null;
  onFocus: (index: number) => void;
}

export function CrashIncluded({ layout, checks, hasDump, focus, onFocus }: ICrashIncludedProps) {
  const { px } = useUiScale();
  const { column, sectionGap, noteFont, checkFont, checkHeight } = layout;
  const lineHeight = `${Math.round(noteFont * 1.45)}px`;

  return (
    <box className="crashIncluded" style={{ width: column.width, marginTop: Math.round(sectionGap / 2) }}>
      <text className="crashIncludedNote" style={{ fontSize: noteFont, width: column.width, lineHeight }}>
        {includedNote}
      </text>
      {checks.length > 0 && (
        <box className="crashIncludedChecks" style={{ marginTop: px(6), marginBottom: px(6) }}>
          {checks.map((check, index) => (
            <CheckRow
              key={check.label}
              width={Math.floor(column.width / checks.length)}
              height={checkHeight}
              font={checkFont}
              label={check.label}
              detail={check.detail}
              checked={check.checked}
              focused={focus === index}
              onHover={() => onFocus(index)}
              onToggle={check.onToggle}
            />
          ))}
        </box>
      )}
      {hasDump && (
        <text className="crashIncludedNote" style={{ fontSize: noteFont, width: column.width, lineHeight }}>
          {dumpNote}
        </text>
      )}
    </box>
  );
}
