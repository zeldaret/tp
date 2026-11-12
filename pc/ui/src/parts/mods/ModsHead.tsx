import type { TMod, TModsLayout } from "@/types/mods";
import { useUiScale } from "@/hooks";
import { FrameButton } from "@/components/buttons/FrameButton";
import "./modsHead.css";

export interface IModsHeadProps {
  layout: TModsLayout;
  mods: readonly TMod[];
  focused: boolean;
  onHover: () => void;
  onOpenFolder: () => void;
}

export function ModsHead({ layout, mods, focused, onHover, onOpenFolder }: IModsHeadProps) {
  const { px } = useUiScale();
  const { summary, folder } = layout;
  const font = px(18);
  const dot = Math.max(4, px(7));
  const enabled = mods.filter((mod) => mod.enabled).length;

  return (
    <>
      <box className="modsHeadSummary" style={{ left: summary.left, top: summary.top, width: summary.width, height: summary.height }}>
        <box className="modsHeadDot" style={{ width: dot, height: dot, marginRight: px(12) }} />
        <text className="modsHeadText" style={{ fontSize: font }}>
          {`${mods.length} INSTALLED`}
        </text>
        <text className="modsHeadDim" style={{ fontSize: font, marginLeft: px(16) }}>
          {`${enabled} ENABLED`}
        </text>
      </box>
      <box className="modsHeadFolder" style={{ left: folder.left, top: folder.top }}>
        <FrameButton
          width={folder.width}
          height={folder.height}
          font={layout.buttonFont}
          label="Open Mods Folder"
          selected={focused}
          onHover={onHover}
          onPress={onOpenFolder}
        />
      </box>
    </>
  );
}
