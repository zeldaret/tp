import { EMenuKey } from "@/types/input";
import type { TBox } from "@/types/layout";
import { EParchmentTone } from "@/types/panels";
import type { TTexturePack } from "@/types/texturePacks";
import { useUiScale } from "@/hooks";
import { Parchment } from "@/components/panels/Parchment";

function priorityText(rank: number, total: number): string {
  if (total <= 1) return "Only pack";
  if (rank === 1) return `1 of ${total}, highest`;
  if (rank === total) return `${rank} of ${total}, lowest`;

  return `${rank} of ${total}`;
}

export interface IPackDetailProps {
  box: TBox;
  pack: TTexturePack;
  rank: number;
  total: number;
  allEnabled: boolean;
  picked: boolean;
}

export function PackDetail({ box, pack, rank, total, allEnabled, picked }: IPackDetailProps) {
  const { px } = useUiScale();
  const roomy = box.height > px(400);

  return (
    <Parchment box={box} title={pack.name} fadeKey={pack.id}>
      <Parchment.Row label="FOLDER" tone={EParchmentTone.Mono}>
        {`texturepacks/${pack.id}`}
      </Parchment.Row>
      <Parchment.Row label="PRIORITY">{priorityText(rank, total)}</Parchment.Row>
      <Parchment.Row label="STATUS">{!pack.enabled ? "Turned off" : allEnabled ? "Active" : "On"}</Parchment.Row>
      <Parchment.Divider />
      <Parchment.Text>{picked ? "Moving" : "When two packs replace the same texture, the one higher in the list wins."}</Parchment.Text>
      {roomy && (
        <Parchment.Footer>
          {!picked && <Parchment.Hint action={EMenuKey.Confirm} label={pack.enabled ? "TURN PACK OFF" : "TURN PACK ON"} />}
          {!picked && <Parchment.Hint action={EMenuKey.Extra} label="CHANGE LOAD ORDER" />}
          {picked && <Parchment.Hint action={EMenuKey.Confirm} label="PLACE HERE" />}
          {picked && <Parchment.Hint action={EMenuKey.Back} label="CANCEL MOVE" />}
        </Parchment.Footer>
      )}
    </Parchment>
  );
}
