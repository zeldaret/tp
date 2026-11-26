import { EModKind } from "@/types/mods";
import { useUiScale } from "@/hooks";
import "./modTag.css";

const kindTags: Readonly<Record<EModKind, string>> = {
  [EModKind.Code]: "CODE",
  [EModKind.Asset]: "ASSETS",
  [EModKind.Mixed]: "CODE + ASSETS",
};

function kindTag(kind: EModKind): string {
  return kindTags[kind] ?? kindTags[EModKind.Code];
}

const kindTones: Readonly<Record<EModKind, string>> = {
  [EModKind.Code]: "Code",
  [EModKind.Asset]: "Asset",
  [EModKind.Mixed]: "Mixed",
};

export interface IModTagProps {
  kind: EModKind;
  font: number;
  parch?: boolean;
}

export function ModTag({ kind, font, parch = false }: IModTagProps) {
  const { px } = useUiScale();
  const tone = parch ? "Parch" : (kindTones[kind] ?? kindTones[EModKind.Code]);

  return (
    <box className={`modTag modTag${tone}`} style={{ height: Math.round(font * 1.6), paddingLeft: px(8), paddingRight: px(8), borderRadius: Math.max(2, px(4)) }}>
      <text className={`modTagText modTagText${tone}`} style={{ fontSize: font }}>
        {kindTag(kind)}
      </text>
    </box>
  );
}
