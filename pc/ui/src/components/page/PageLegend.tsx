import type { TLegendEntry } from "@/types/input";
import { pressMenuKey, useUiScale } from "@/hooks";
import { PromptGlyph } from "@/components/buttons/PromptGlyph";
import "./pageLegend.css";

export interface IPageLegendProps {
  entries: readonly TLegendEntry[];
  delay?: number;
}

export function PageLegend({ entries, delay = 0 }: IPageLegendProps) {
  const { px } = useUiScale();
  const glyph = px(28);
  const rowMargin = px(6);
  const headerHeight = px(112);
  const totalHeight = entries.length * glyph + Math.max(0, entries.length - 1) * rowMargin;
  const top = Math.max(0, Math.round((headerHeight - totalHeight) / 2));

  return (
    <box className="pageLegend" style={{ right: px(58), top, animationDelay: `${delay}ms` }}>
      {entries.map((entry) => (
        <box key={entry.label} className="pageLegendRow" style={{ marginBottom: px(6) }} onClick={() => pressMenuKey(entry.key)}>
          <text className="pageLegendText" style={{ fontSize: px(20), marginRight: px(10) }}>
            {entry.label}
          </text>
          <PromptGlyph action={entry.key} size={glyph} />
        </box>
      ))}
    </box>
  );
}
