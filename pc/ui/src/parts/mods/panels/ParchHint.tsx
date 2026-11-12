import type { TPromptKey } from "@/types/input";
import { useUiScale } from "@/hooks";
import { PromptGlyph } from "@/components/buttons/PromptGlyph";
import "./parchHint.css";

export interface IParchHintProps {
  action: TPromptKey;
  label: string;
  font: number;
  last?: boolean;
}

export function ParchHint({ action, label, font, last = false }: IParchHintProps) {
  const { px } = useUiScale();

  return (
    <box className="parchHint" style={{ marginBottom: last ? 0 : px(10) }}>
      <PromptGlyph action={action} size={px(26)} />
      <text className="parchmentKey" style={{ fontSize: font, marginLeft: px(12) }}>
        {label}
      </text>
    </box>
  );
}
