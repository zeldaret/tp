import type { TReportButton } from "@/types/report";
import { useUiScale } from "@/hooks";
import { FrameButton } from "@/components/buttons/FrameButton";
import { ReportLink } from "./ReportLink";
import "./reportButtons.css";

export interface IReportButtonsProps {
  buttons: readonly TReportButton[];
  width: number;
  height: number;
  font: number;
  focus: number | null;
  onFocus: (index: number) => void;
}

export function ReportButtons({ buttons, width, height, font, focus, onFocus }: IReportButtonsProps) {
  const { px } = useUiScale();
  const [primary, ...others] = buttons;
  if (!primary) return null;

  return (
    <box className="reportButtons" style={{ height, gap: px(18) }}>
      <FrameButton width={width} height={height} font={font} label={primary.label} selected={focus === 0} onHover={() => onFocus(0)} onPress={primary.onPress} />
      {others.map((button, position) => {
        const index = position + 1;

        return (
          <ReportLink
            key={button.label}
            height={height}
            font={Math.round(font * 0.86)}
            label={button.label}
            selected={focus === index}
            onHover={() => onFocus(index)}
            onPress={button.onPress}
          />
        );
      })}
    </box>
  );
}
