import type { TLegendEntry } from "@/types/input";
import { useUiScale } from "@/hooks";
import { PromptGlyph } from "@/components/buttons/PromptGlyph";
import "./pageLegend.css";

export interface IPageLegendProps {
  entries: readonly TLegendEntry[];
  delay?: number;
}

export function PageLegend({ entries, delay = 0 }: IPageLegendProps) {
  const { px } = useUiScale();
  const glyph = px(28);

  return (
    <box className="pageLegend" style={{ right: px(58), top: px(34), animationDelay: `${delay}ms` }}>
      {entries.map((entry) => (
        <box key={entry.label} className="pageLegendRow" style={{ marginBottom: px(6) }}>
          <text className="pageLegendText" style={{ fontSize: px(20), marginRight: px(10) }}>
            {entry.label}
          </text>
          <PromptGlyph action={entry.key} size={glyph} />
        </box>
      ))}
    </box>
  );
}
