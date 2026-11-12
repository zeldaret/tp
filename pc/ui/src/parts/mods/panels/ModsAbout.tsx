import { EModKind } from "@/types/mods";
import type { TModsLayout } from "@/types/mods";
import { useUiScale } from "@/hooks";
import { Parchment } from "@/components/panels/Parchment";
import { parchmentBody } from "@/utils/panels/parchmentBody";
import { ModTag } from "@/parts/mods/list/ModTag";
import "./modsAbout.css";

const kindTexts: readonly { kind: EModKind; text: string }[] = [
  { kind: EModKind.Code, text: "Changes how the game plays through code hooks." },
  { kind: EModKind.Asset, text: "Replaces models, textures or sounds." },
  { kind: EModKind.Mixed, text: "Both, often with its own settings panel." },
];

export interface IModsAboutProps {
  layout: TModsLayout;
}

export function ModsAbout({ layout }: IModsAboutProps) {
  const ui = useUiScale();
  const { px } = ui;
  const { side, bodyFont, smallFont } = layout;
  const titleFont = px(30);
  const textWidth = parchmentBody(ui, side, titleFont).width;

  return (
    <Parchment box={side} title="About Mods" font={titleFont}>
      <text className="parchmentText" style={{ fontSize: bodyFont, width: textWidth, lineHeight: `${Math.round(bodyFont * 1.45)}px` }}>
        Mods are packages placed in the mods folder. They load in list order when the game starts.
      </text>
      <box className="modsAboutRule" style={{ marginTop: px(18), marginBottom: px(18) }} />
      {kindTexts.map((entry) => (
        <box key={entry.kind} className="modsAboutKind" style={{ marginBottom: px(14) }}>
          <box className="modsAboutTag" style={{ marginBottom: px(6) }}>
            <ModTag kind={entry.kind} font={Math.round(smallFont * 0.8)} parch />
          </box>
          <text className="parchmentText" style={{ fontSize: smallFont, width: textWidth, lineHeight: `${Math.round(smallFont * 1.4)}px` }}>
            {entry.text}
          </text>
        </box>
      ))}
    </Parchment>
  );
}
