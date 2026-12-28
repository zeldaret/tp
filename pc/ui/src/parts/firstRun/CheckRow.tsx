import { useUiScale } from "@/hooks";
import "./checkRow.css";

export interface ICheckRowProps {
  width: number;
  height: number;
  font: number;
  label: string;
  detail?: string;
  leading?: boolean;
  checked: boolean;
  focused: boolean;
  onHover: () => void;
  onToggle: () => void;
}

export function CheckRow({ width, height, font, label, detail, leading = false, checked, focused, onHover, onToggle }: ICheckRowProps) {
  const { px } = useUiScale();
  const boxSize = Math.round(height * 0.52);
  const borderWidth = Math.max(1, px(2));
  const markSize = boxSize - borderWidth * 2;

  return (
    <box className={leading ? "checkRow checkRowLeading" : "checkRow"} style={{ width, height }} onPointerEnter={onHover} onClick={onToggle}>
      {focused && <box className="checkRowGlow" style={{ width, height, borderRadius: px(6) }} />}
      {focused && <box className="checkRowLine" style={{ top: height - 1, width }} />}
      <box
        className={focused ? "checkRowBox checkRowBoxFocused" : "checkRowBox"}
        style={{ width: boxSize, height: boxSize, borderWidth, borderRadius: px(4), marginRight: px(16) }}
      >
        {checked && (
          <svg viewBox="0 0 20 20" style={{ width: markSize, height: markSize }}>
            <path d="M 4 10.5 L 8.5 15 L 16 5.5" fill="none" stroke="#f0cf6a" strokeWidth={2.6} strokeLinecap="round" strokeLinejoin="round" />
          </svg>
        )}
      </box>
      <text className={checked ? "checkRowLabel checkRowLabelOn" : "checkRowLabel"} style={{ fontSize: font }}>
        {label}
      </text>
      {detail && (
        <text className="checkRowDetail" style={{ fontSize: Math.round(font * 0.86), marginLeft: px(14) }}>
          {detail}
        </text>
      )}
    </box>
  );
}
