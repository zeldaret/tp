import { EMenuKey } from "@/types/input";
import type { TBox } from "@/types/layout";
import type { TTexturePack } from "@/types/texturePacks";
import { useUiScale } from "@/hooks";
import { Parchment } from "@/components/panels/Parchment";
import { ParchmentHint } from "@/components/panels/ParchmentHint";
import { ParchmentRow } from "@/components/panels/ParchmentRow";
import "./packDetail.css";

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
  const body = px(20);
  const small = px(16);
  const labelWidth = px(112);
  const gap = px(5);
  const glyph = px(26);
  const roomy = box.height > px(400);

  return (
    <Parchment box={box} title={pack.name} font={px(28)}>
      <box key={pack.id} className="packDetail">
        <ParchmentRow label="FOLDER" labelWidth={labelWidth} labelFont={small} font={body} gap={gap} mono>
          {`texturepacks/${pack.id}`}
        </ParchmentRow>
        <ParchmentRow label="PRIORITY" labelWidth={labelWidth} labelFont={small} font={body} gap={gap}>
          {priorityText(rank, total)}
        </ParchmentRow>
        <ParchmentRow label="STATUS" labelWidth={labelWidth} labelFont={small} font={body} gap={gap}>
          {!pack.enabled ? "Turned off" : allEnabled ? "Active" : "On"}
        </ParchmentRow>
        <box className="parchmentDivider" style={{ marginTop: px(8), marginBottom: px(12) }} />
        <text className="parchmentText" style={{ fontSize: body, lineHeight: `${Math.round(body * 1.42)}px` }}>
          {picked
            ? "Moving"
            : "When two packs replace the same texture, the one higher in the list wins."}
        </text>
        <box className="packDetailSpacer" />
        {roomy && !picked && <ParchmentHint action={EMenuKey.Confirm} label={pack.enabled ? "TURN PACK OFF" : "TURN PACK ON"} glyph={glyph} font={small} />}
        {roomy && !picked && <ParchmentHint action={EMenuKey.Extra} label="CHANGE LOAD ORDER" glyph={glyph} font={small} last />}
        {roomy && picked && <ParchmentHint action={EMenuKey.Confirm} label="PLACE HERE" glyph={glyph} font={small} />}
        {roomy && picked && <ParchmentHint action={EMenuKey.Back} label="CANCEL MOVE" glyph={glyph} font={small} last />}
      </box>
    </Parchment>
  );
}
