import { EMenuKey } from "@/types/input";
import { EModKind } from "@/types/mods";
import type { TMod, TModsLayout } from "@/types/mods";
import { useUiScale } from "@/hooks";
import { Parchment } from "@/components/panels/Parchment";
import { parchmentBody } from "@/utils/panels/parchmentBody";
import { ParchHint } from "./ParchHint";
import { ParchMeta } from "./ParchMeta";
import "./modDetail.css";

const kindNames: Readonly<Record<EModKind, string>> = {
  [EModKind.Code]: "Code mod",
  [EModKind.Asset]: "Asset mod",
  [EModKind.Mixed]: "Code and assets",
};

function kindName(kind: EModKind): string {
  return kindNames[kind] ?? kindNames[EModKind.Code];
}

export interface IModDetailProps {
  layout: TModsLayout;
  mod: TMod;
  order: number;
  total: number;
  picked: boolean;
}

export function ModDetail({ layout, mod, order, total, picked }: IModDetailProps) {
  const ui = useUiScale();
  const { px } = ui;
  const { detail, bodyFont, smallFont } = layout;
  const titleFont = px(30);
  const textWidth = parchmentBody(ui, detail, titleFont).width;
  const keyWidth = px(140);
  const hints = detail.height >= px(480);
  const showFolder = detail.height >= px(520);

  return (
    <Parchment box={detail} title={mod.name} font={titleFont}>
      <box key={mod.id} className="modDetail">
        <ParchMeta label="AUTHOR" value={mod.author} keyWidth={keyWidth} font={bodyFont} keyFont={smallFont} />
        <ParchMeta label="VERSION" value={mod.version} keyWidth={keyWidth} font={bodyFont} keyFont={smallFont} mono />
        <ParchMeta label="TYPE" value={kindName(mod.kind)} keyWidth={keyWidth} font={bodyFont} keyFont={smallFont} />
        <ParchMeta label="LOAD ORDER" value={`${order} of ${total}`} keyWidth={keyWidth} font={bodyFont} keyFont={smallFont} />
        <ParchMeta label="STATUS" value={mod.enabled ? "Enabled" : "Disabled"} keyWidth={keyWidth} font={bodyFont} keyFont={smallFont} good={mod.enabled} />
        <box className="modDetailRule" style={{ marginTop: px(10), marginBottom: px(16) }} />
        <text className="parchmentText" style={{ fontSize: bodyFont, width: textWidth, lineHeight: `${Math.round(bodyFont * 1.45)}px` }}>
          {mod.description}
        </text>
        {mod.error && (
          <text className="parchmentNote" style={{ fontSize: smallFont, width: textWidth, marginTop: px(18) }}>
            {mod.error}
          </text>
        )}
        {mod.needsRestart && (
          <text className="parchmentNote" style={{ fontSize: smallFont, width: textWidth, marginTop: px(18) }}>
            Takes effect after restarting the game
          </text>
        )}
        {picked && (
          <text className="parchmentNote" style={{ fontSize: smallFont, width: textWidth, marginTop: px(18) }}>
            Moving. Mods lower in the list load later and win over earlier ones.
          </text>
        )}
        <box className="modDetailSpacer" />
        {showFolder && <ParchMeta label="FOLDER" value={mod.rootPath} keyWidth={keyWidth} font={smallFont} keyFont={smallFont} mono />}
        {hints && !picked && <ParchHint action={EMenuKey.Confirm} label={mod.enabled ? "DISABLE MOD" : "ENABLE MOD"} font={smallFont} />}
        {hints && !picked && <ParchHint action={EMenuKey.Extra} label="CHANGE LOAD ORDER" font={smallFont} last />}
        {hints && picked && <ParchHint action={EMenuKey.Confirm} label="PLACE HERE" font={smallFont} />}
        {hints && picked && <ParchHint action={EMenuKey.Back} label="CANCEL MOVE" font={smallFont} last />}
      </box>
    </Parchment>
  );
}
