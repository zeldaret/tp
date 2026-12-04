import { ENoteKind } from "@/types/updates";
import type { TUpdateRelease } from "@/types/updates";
import { useUiScale } from "@/hooks";
import { formatReleaseDate } from "@/utils/updates/formatReleaseDate";
import { noteLines } from "@/utils/updates/noteLines";
import "./releaseEntry.css";

export interface IReleaseEntryProps {
  release: TUpdateRelease;
  width: number;
  font: number;
  installed: boolean;
}

export function ReleaseEntry({ release, width, font, installed }: IReleaseEntryProps) {
  const { px } = useUiScale();
  const smallFont = Math.round(font * 0.8);

  return (
    <box className="releaseEntry" style={{ width }}>
      <box className="releaseEntryHead">
        <text className="releaseEntryName" style={{ fontSize: Math.round(font * 1.15) }}>
          {release.name}
        </text>
        {installed && (
          <text className="releaseEntryTag" style={{ fontSize: smallFont, marginLeft: px(12) }}>
            INSTALLED
          </text>
        )}
      </box>
      <text className="releaseEntryDate" style={{ fontSize: smallFont, marginTop: px(4), marginBottom: px(10) }}>
        {formatReleaseDate(release.published)}
      </text>
      {noteLines(release.notes).map((line, index) => (
        <text
          key={index}
          className={line.kind === ENoteKind.Heading ? "releaseEntryHeading" : "releaseEntryLine"}
          style={{ fontSize: line.kind === ENoteKind.Heading ? smallFont : font, marginTop: line.kind === ENoteKind.Heading ? px(10) : px(4), width }}
        >
          {line.kind === ENoteKind.Bullet ? `\u2022  ${line.text}` : line.text}
        </text>
      ))}
    </box>
  );
}
