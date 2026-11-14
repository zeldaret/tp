import type { TPromptKey } from "@/types/input";
import { useUiScale } from "@/hooks";
import { PromptGlyph } from "@/components/buttons/PromptGlyph";
import { useParchmentScale } from "./parchmentScale";

export interface IParchmentHintProps {
  action: TPromptKey | readonly TPromptKey[];
  label: string;
  onPress?: () => void;
}

export function ParchmentHint({ action, label, onPress }: IParchmentHintProps) {
  const { px } = useUiScale();
  const { smallFont, glyph } = useParchmentScale();
  const actions: readonly TPromptKey[] = Array.isArray(action) ? action : [action];

  return (
    <box className="parchmentHint" onClick={onPress}>
      {actions.map((key, position) => (
        <box key={key} className="parchmentHintGlyph" style={{ marginLeft: position > 0 ? px(6) : 0 }}>
          <PromptGlyph action={key} size={glyph} />
        </box>
      ))}
      <text className="parchmentKey" style={{ fontSize: smallFont, marginLeft: px(12) }}>
        {label}
      </text>
    </box>
  );
}
