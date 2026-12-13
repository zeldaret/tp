import type { TRowButton } from "@/types/buttons";
import { EFormFactor } from "@/types/engine";
import type { TMod, TModsLayout } from "@/types/mods";
import { useUiScale } from "@/hooks";
import { ButtonRow } from "@/components/buttons/ButtonRow";
import "./modsHead.css";

const headButtons: readonly TRowButton[] = [{ label: "Browse Mods" }, { label: "Reload Mods" }, { label: "Open Mods Folder" }];
const phoneHeadButtons: readonly TRowButton[] = [{ label: "Browse" }, { label: "Reload" }, { label: "Folder" }];

export interface IModsHeadProps {
  layout: TModsLayout;
  mods: readonly TMod[];
  focus: number | null;
  onFocus: (action: number) => void;
  onPress: (action: number) => void;
}

export function ModsHead({ layout, mods, focus, onFocus, onPress }: IModsHeadProps) {
  const { px, formFactor } = useUiScale();
  const { summary, headActions } = layout;
  const font = px(18);
  const dot = Math.max(4, px(7));
  const enabled = mods.filter((mod) => mod.enabled).length;

  return (
    <>
      {layout.showSummary && (
        <box className="modsHeadSummary" style={{ left: summary.left, top: summary.top, width: summary.width, height: summary.height }}>
          <box className="modsHeadDot" style={{ width: dot, height: dot, marginRight: px(12) }} />
          <text className="modsHeadText" style={{ fontSize: font }}>
            {`${mods.length} INSTALLED`}
          </text>
          <text className="modsHeadDim" style={{ fontSize: font, marginLeft: px(16) }}>
            {`${enabled} ENABLED`}
          </text>
        </box>
      )}
      <ButtonRow
        box={headActions}
        buttons={formFactor === EFormFactor.Phone ? phoneHeadButtons : headButtons}
        buttonWidth={layout.headButtonWidth}
        height={headActions.height}
        gap={layout.buttonGap}
        font={layout.buttonFont}
        focus={focus}
        onFocus={onFocus}
        onPress={onPress}
      />
    </>
  );
}
