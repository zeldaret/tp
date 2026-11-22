import type { TBox } from "@/types/layout";
import { EParchmentTone } from "@/types/panels";
import { Parchment } from "@/components/panels/Parchment";

export interface IPacksAboutProps {
  box: TBox;
}

export function PacksAbout({ box }: IPacksAboutProps) {
  return (
    <Parchment box={box} title="About Texture Packs">
      <Parchment.Text>A texture pack is a folder of replacement textures. Packs are found when the game starts or when you reload them here.</Parchment.Text>
      <Parchment.Divider />
      <Parchment.Text>When two packs replace the same texture, the one higher in the list wins.</Parchment.Text>
      <Parchment.Row label="FOLDER" tone={EParchmentTone.Mono}>
        texturepacks/
      </Parchment.Row>
    </Parchment>
  );
}
