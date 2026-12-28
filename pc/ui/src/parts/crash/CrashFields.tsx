import { ECrashZone, EReportField } from "@/types/report";
import type { TCrashLayout, TReportText } from "@/types/report";
import { useUiScale } from "@/hooks";
import { ReportField } from "@/parts/report/ReportField";
import "./crashFields.css";

export interface ICrashFieldsProps {
  layout: TCrashLayout;
  text: TReportText;
  zone: ECrashZone;
  onZone: (zone: ECrashZone) => void;
}

export function CrashFields({ layout, text, zone, onZone }: ICrashFieldsProps) {
  const { px } = useUiScale();
  const { column, sectionGap, fieldFont, descriptionHeight, contactHeight } = layout;

  return (
    <box className="crashFields" style={{ marginTop: sectionGap, gap: px(12) }}>
      <ReportField
        name={EReportField.Description}
        width={column.width}
        height={descriptionHeight}
        font={fieldFont}
        placeholder="What were you doing? (optional)"
        text={text}
        selected={zone === ECrashZone.Description}
        onHover={() => onZone(ECrashZone.Description)}
      />
      <ReportField
        name={EReportField.Contact}
        width={column.width}
        height={contactHeight}
        font={fieldFont}
        placeholder="Discord or email, in case we have a question (optional)"
        text={text}
        selected={zone === ECrashZone.Contact}
        onHover={() => onZone(ECrashZone.Contact)}
      />
    </box>
  );
}
