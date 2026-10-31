import { useInputMethod, useUiScale } from "@/hooks";
import { ButtonGlyph } from "@/components/buttons/ButtonGlyph";
import { CONFIRM_BACK_PROMPTS } from "@/components/buttons/prompts";
import "./menuLegend.css";

export function MenuLegend() {
  const { px } = useUiScale();
  const method = useInputMethod();
  const glyph = px(28);

  return (
    <box className="menuLegend" style={{ right: px(58), top: px(34) }}>
      {CONFIRM_BACK_PROMPTS[method].map((prompt) => (
        <box key={prompt.label} className="menuLegendRow" style={{ marginBottom: px(6) }}>
          <text className="menuLegendText" style={{ fontSize: px(20), marginRight: px(10) }}>
            {prompt.label}
          </text>
          <ButtonGlyph kind={prompt.kind} text={prompt.text} size={glyph} />
        </box>
      ))}
    </box>
  );
}
