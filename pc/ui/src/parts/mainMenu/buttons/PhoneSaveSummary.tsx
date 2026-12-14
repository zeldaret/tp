import type { TSaveSlot } from "@/types/saves";
import type { TPhoneContinueLayout } from "@/types/mainMenu";
import { GlossyHeart } from "@/components/saves/GlossyHeart";
import { formatPlayTime } from "@/utils/format/formatPlayTime";
import { formatSavedAt } from "@/utils/format/formatSavedAt";
import "./phoneSaveSummary.css";

const saveBlueColor = "#b4bcf4";
const saveTimeGreenColor = "#b6d97c";

export interface IPhoneSaveSummaryProps {
  save: TSaveSlot;
  layout: TPhoneContinueLayout;
}

export function PhoneSaveSummary({ save, layout }: IPhoneSaveSummaryProps) {
  const { innerWidth, heartsPerRow, heartSpacing, heartSize, columnWidth } = layout;
  const heartRows = [0, 1]
    .map((row) => Math.max(0, Math.min(heartsPerRow, save.hearts - row * heartsPerRow)))
    .filter((count) => count > 0);
  const heartsWidth = (heartRows[0] ?? 0) * heartSpacing;
  const nameWidth = Math.max(0, innerWidth - heartsWidth - (heartsWidth > 0 ? layout.heartsGap : 0));

  const stat = (caption: string, value: string, color: string) => (
    <box className="phoneSaveSummaryStat" style={{ width: columnWidth }}>
      <text className="phoneSaveSummaryCaption" style={{ width: columnWidth, fontSize: layout.captionFont, color, marginBottom: layout.captionGap }}>
        {caption}
      </text>
      <text className="phoneSaveSummaryValue" style={{ width: columnWidth, fontSize: layout.valueFont, color }}>
        {value}
      </text>
    </box>
  );

  return (
    <box className="phoneSaveSummary" style={{ width: innerWidth }}>
      <box className="phoneSaveSummaryHead" style={{ width: innerWidth }}>
        <text className="phoneSaveSummaryName" style={{ width: nameWidth, fontSize: layout.nameFont }}>
          {save.name ?? ""}
        </text>
        {heartRows.length > 0 && (
          <box className="phoneSaveSummaryHearts" style={{ width: heartsWidth, marginLeft: layout.heartsGap }}>
            {heartRows.map((count, row) => (
              <box key={row} className="phoneSaveSummaryHeartRow" style={{ height: heartSize }}>
                {Array.from({ length: count }, (_, heart) => (
                  <box key={heart} className="phoneSaveSummaryHeart" style={{ width: heartSpacing }}>
                    <GlossyHeart size={heartSize} />
                  </box>
                ))}
              </box>
            ))}
          </box>
        )}
      </box>
      <text className="phoneSaveSummaryArea" style={{ width: innerWidth, fontSize: layout.areaFont, marginTop: layout.areaGap }}>
        {save.location ?? ""}
      </text>
      <box className="phoneSaveSummaryStats" style={{ width: innerWidth, marginTop: layout.statsGap, gap: layout.columnGap }}>
        {stat("Save time", formatSavedAt(save.lastPlayedISO), saveBlueColor)}
        {stat("Total play time", formatPlayTime(save.hours), saveTimeGreenColor)}
      </box>
    </box>
  );
}
