import { useUiScale } from "@/hooks";
import "./parchMeta.css";

export interface IParchMetaProps {
  label: string;
  value: string;
  keyWidth: number;
  font: number;
  keyFont: number;
  mono?: boolean;
  good?: boolean;
}

export function ParchMeta({ label, value, keyWidth, font, keyFont, mono = false, good = false }: IParchMetaProps) {
  const { px } = useUiScale();
  const valueClass = mono ? "parchMetaMono" : good ? "parchMetaGood" : "parchMetaText";

  return (
    <box className="parchMeta" style={{ marginBottom: px(7) }}>
      <text className="parchmentKey" style={{ fontSize: keyFont, width: keyWidth }}>
        {label}
      </text>
      <text className={valueClass} style={{ fontSize: mono ? Math.round(font * 0.86) : font }}>
        {value}
      </text>
    </box>
  );
}
