import type { TBox } from "@/types/layout";
import { useUiScale } from "@/hooks";
import { Parchment } from "@/components/panels/Parchment";
import { ParchmentRow } from "@/components/panels/ParchmentRow";

export interface IPacksAboutProps {
  box: TBox;
}

export function PacksAbout({ box }: IPacksAboutProps) {
  const { px } = useUiScale();
  const body = px(21);
  const line = `${Math.round(body * 1.45)}px`;

  return (
    <Parchment box={box} title="About Texture Packs" font={px(28)}>
      <text className="parchmentText" style={{ fontSize: body, lineHeight: line }}>
        A texture pack is a folder of replacement textures. Packs are found when the game starts or when you reload them here.
      </text>
      <box className="parchmentDivider" style={{ marginTop: px(18), marginBottom: px(18) }} />
      <text className="parchmentText" style={{ fontSize: body, lineHeight: line, marginBottom: px(18) }}>
        When two packs replace the same texture, the one higher in the list wins.
      </text>
      <ParchmentRow label="FOLDER" labelWidth={px(110)} labelFont={px(16)} font={body} gap={0} mono>
        texturepacks/
      </ParchmentRow>
    </Parchment>
  );
}
