import { useUiScale } from "@/hooks";
import "./reportLink.css";

export interface IReportLinkProps {
  height: number;
  font: number;
  label: string;
  selected: boolean;
  quiet?: boolean;
  onHover: () => void;
  onPress: () => void;
}

export function ReportLink({ height, font, label, selected, quiet = false, onHover, onPress }: IReportLinkProps) {
  const { px } = useUiScale();
  const lineHeight = Math.max(1, px(2));
  const lineGap = px(5);
  const labelClass = selected ? "reportLinkLabel reportLinkLabelOn" : quiet ? "reportLinkLabel reportLinkLabelQuiet" : "reportLinkLabel";

  return (
    <box className="reportLink" style={{ height, paddingLeft: px(20), paddingRight: px(20), paddingTop: lineHeight + lineGap }} onPointerEnter={onHover} onClick={onPress}>
      <text className={labelClass} style={{ fontSize: font }}>
        {label}
      </text>
      <box className={selected ? "reportLinkLine reportLinkLineOn" : "reportLinkLine"} style={{ height: lineHeight, marginTop: lineGap }} />
    </box>
  );
}
