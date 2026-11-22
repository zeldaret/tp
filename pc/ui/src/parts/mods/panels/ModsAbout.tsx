import { EModKind } from "@/types/mods";
import type { TModsLayout } from "@/types/mods";
import { useUiScale } from "@/hooks";
import { Parchment } from "@/components/panels/Parchment";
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
  const { px } = useUiScale();

  return (
    <Parchment box={layout.side} title="About Mods">
      <Parchment.Text>Mods are packages placed in the mods folder. They load in list order when the game starts.</Parchment.Text>
      <Parchment.Divider />
      {kindTexts.map((entry) => (
        <box key={entry.kind} className="modsAboutKind">
          <box className="modsAboutTag" style={{ marginBottom: px(6) }}>
            <ModTag kind={entry.kind} font={Math.round(layout.smallFont * 0.8)} parch />
          </box>
          <Parchment.Text small>{entry.text}</Parchment.Text>
        </box>
      ))}
    </Parchment>
  );
}
