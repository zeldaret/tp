import type { TBox } from "@/types/layout";
import type { TTexturePack } from "@/types/texturePacks";
import { useUiScale } from "@/hooks";
import { strokeWidth } from "@/engine/boxes";
import "./packPreview.css";

export interface IPackPreviewProps {
  box: TBox;
  pack: TTexturePack;
  enabled: boolean;
}

export function PackPreview({ box, pack, enabled }: IPackPreviewProps) {
  const { scale, px } = useUiScale();
  const border = strokeWidth(scale);
  const inset = px(8);
  const stage = { left: inset, top: inset, width: box.width - inset * 2 - border * 2, height: box.height - inset * 2 - border * 2 };
  const titleFont = Math.round(Math.min(px(28), stage.height * 0.16));
  const subFont = Math.round(Math.min(px(16), stage.width * 0.032));

  return (
    <box className="packPreview" style={{ left: box.left, top: box.top, width: box.width, height: box.height, borderWidth: border, borderRadius: px(10) }}>
      <box key={pack.id} className="packPreviewStage" style={{ ...stage, borderRadius: px(5) }}>
        {pack.preview ? (
          <image className="packPreviewImage" src={`texturepacks/${pack.id}/preview.png`} style={{ width: stage.width, height: stage.height }} />
        ) : (
          <box className="packPreviewCenter" style={{ width: stage.width, height: stage.height }}>
            <text className="packPreviewTitle" style={{ fontSize: titleFont }}>
              {pack.name}
            </text>
            <text className="packPreviewSub" style={{ fontSize: subFont, marginTop: px(6) }}>
              Add a preview.png to this pack's folder to show it here
            </text>
          </box>
        )}
        {/* workaround. creact doesnt support grayscale yet :( */}
        {!enabled && (
          <box className="packPreviewCenter packPreviewOff" style={{ width: stage.width, height: stage.height }}>
            <text className="packPreviewTitle" style={{ fontSize: titleFont }}>
              Packs Turned Off
            </text>
            <text className="packPreviewSub" style={{ fontSize: subFont, marginTop: px(6) }}>
              Turn them on to replace textures in game
            </text>
          </box>
        )}
      </box>
    </box>
  );
}
