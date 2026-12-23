import type { TGameToast } from "@/types/toast";
import { useUiScale } from "@/hooks";
import { strokeWidth } from "@/engine/boxes";

export interface IGameToastCardProps {
  toast: TGameToast;
  height: number;
}

export function GameToastCard({ toast, height }: IGameToastCardProps) {
  const { scale, px } = useUiScale();

  return (
    <box className="gameToastEnter">
      <box
        className="gameToast"
        style={{
          gap: px(16),
          height,
          paddingLeft: px(toast.image ? 12 : 20),
          paddingRight: px(20),
          borderRadius: px(8),
          borderWidth: strokeWidth(scale, 1.5),
          borderColor: toast.color,
        }}
      >
        {toast.image ? <image src={toast.image} style={{ width: px(128), height: px(72), borderRadius: px(4) }} /> : null}
        <box className="gameToastLines" style={{ gap: px(2) }}>
          <text className="gameToastTitle" style={{ fontSize: px(19) }}>
            {toast.title}
          </text>
          {toast.detail ? (
            <text className="gameToastDetail" style={{ fontSize: px(15) }}>
              {toast.detail}
            </text>
          ) : null}
        </box>
      </box>
    </box>
  );
}
