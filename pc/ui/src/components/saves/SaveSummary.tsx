import type { TSaveSlot } from "@/types/saves";
import { formatPlayTime } from "@/utils/format/formatPlayTime";
import { formatSavedAt } from "@/utils/format/formatSavedAt";
import { GlossyHeart } from "./GlossyHeart";
import "./saveSummary.css";

const heartsPerRow = 10;
const ink = "#e4e2dc";
const saveBlueColor = "#b4bcf4";
const saveTimeGreenColor = "#b6d97c";

export interface ISaveSummaryProps {
  save: TSaveSlot;
  size: number;
}

export function SaveSummary({ save, size }: ISaveSummaryProps) {
  const at = (basePixels: number): number => Math.round(basePixels * size);

  const labelWidth = at(252);
  const labelGap = at(25);
  const heartSize = at(28);
  const heartSpacing = at(38);
  const largeFont = at(29);
  const smallFont = at(22);
  const separatorWidth = at(562);
  const separatorHeight = Math.max(1, at(1));

  const label = (text: string, fontSize: number, color: string, letterSpacing: number) => (
    <text className="saveSummaryText saveSummaryLabel" style={{ width: labelWidth, fontSize, letterSpacing, color, marginRight: labelGap }}>
      {text}
    </text>
  );

  const value = (text: string, color: string) => (
    <text className="saveSummaryText" style={{ fontSize: largeFont, letterSpacing: at(3), color }}>
      {text}
    </text>
  );

  const heartRow = (row: number) => {
    const count = Math.max(0, Math.min(heartsPerRow, save.hearts - row * heartsPerRow));

    return (
      <box className="saveSummaryHearts" style={{ height: heartSize }}>
        {Array.from({ length: count }, (_, i) => (
          <box key={i} className="saveSummaryHeart" style={{ width: heartSpacing }}>
            <GlossyHeart size={heartSize} />
          </box>
        ))}
      </box>
    );
  };

  const separator = <box className="saveSummarySeparator" style={{ width: separatorWidth, height: separatorHeight }} />;

  return (
    <box className="saveSummary">
      <box className="saveSummaryRow" style={{ height: at(31) }}>
        {label(save.name ?? "", largeFont, ink, at(1))}
        {heartRow(0)}
      </box>
      <box className="saveSummaryRow" style={{ height: at(27) }}>
        {label(save.location ?? "", smallFont, ink, at(3))}
        {heartRow(1)}
      </box>
      {separator}
      <box className="saveSummaryRow" style={{ height: at(36) }}>
        {label("Save time", smallFont, saveBlueColor, at(2))}
        {value(formatSavedAt(save.lastPlayedISO), saveBlueColor)}
      </box>
      {separator}
      <box className="saveSummaryRow" style={{ height: at(38) }}>
        {label("Total play time", smallFont, saveTimeGreenColor, at(2))}
        {value(formatPlayTime(save.hours), saveTimeGreenColor)}
      </box>
    </box>
  );
}
