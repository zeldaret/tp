import type { TPromptKey } from "@/types/input";
import { useUiScale } from "@/hooks";
import { PromptGlyph } from "@/components/buttons/PromptGlyph";
import "./parchmentHint.css";

export interface IParchmentHintProps {
  action: TPromptKey;
  label: string;
  glyph: number;
  font: number;
  last?: boolean;
}

export function ParchmentHint({ action, label, glyph, font, last = false }: IParchmentHintProps) {
  const { px } = useUiScale();

  return (
    <box className="parchmentHint" style={{ marginBottom: last ? 0 : px(10) }}>
      <PromptGlyph action={action} size={glyph} />
      <text className="parchmentKey" style={{ fontSize: font, marginLeft: px(12) }}>
        {label}
      </text>
    </box>
  );
}
