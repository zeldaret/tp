import type { TBox } from "@/types/layout";
import { EBugZone, EReportField } from "@/types/report";
import type { TBugReportLayout, TReportText } from "@/types/report";
import { ReportField } from "@/parts/report/ReportField";
import "./bugFields.css";

type TBugField = {
  name: EReportField;
  zone: EBugZone;
  placeholder: string;
  boxOf: (layout: TBugReportLayout) => TBox;
};

const fields: readonly TBugField[] = [
  { name: EReportField.Title, zone: EBugZone.Title, placeholder: "Sum it up in a few words", boxOf: (layout) => layout.title },
  { name: EReportField.Description, zone: EBugZone.Description, placeholder: "What happened, and how can we make it happen too?", boxOf: (layout) => layout.description },
  { name: EReportField.Contact, zone: EBugZone.Contact, placeholder: "Discord or email (optional)", boxOf: (layout) => layout.contact },
];

export interface IBugFieldsProps {
  layout: TBugReportLayout;
  text: TReportText;
  zone: EBugZone;
  onZone: (zone: EBugZone) => void;
}

export function BugFields({ layout, text, zone, onZone }: IBugFieldsProps) {
  return (
    <>
      {fields.map((field) => {
        const box = field.boxOf(layout);

        return (
          <box key={field.name} className="bugField" style={box}>
            <ReportField
              name={field.name}
              width={box.width}
              height={box.height}
              font={layout.font}
              placeholder={field.placeholder}
              text={text}
              selected={zone === field.zone}
              onHover={() => onZone(field.zone)}
            />
          </box>
        );
      })}
    </>
  );
}
