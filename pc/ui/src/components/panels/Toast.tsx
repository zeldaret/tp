import { EToastTone } from "@/types/toast";
import type { TToast } from "@/types/toast";
import { useUiScale } from "@/hooks";
import { strokeWidth } from "@/engine/boxes";
import "./toast.css";

const toneColors: Readonly<Record<EToastTone, string>> = {
  [EToastTone.Info]: "#e8c15a",
  [EToastTone.Success]: "#b6d97c",
  [EToastTone.Warn]: "#e0957a",
};

export interface IToastProps {
  toast: TToast;
}

export function Toast({ toast }: IToastProps) {
  const { screen, scale, px } = useUiScale();
  if (!toast.message) return null;

  const color = toneColors[toast.tone];
  const height = px(52);
  const dot = Math.max(4, px(9));

  return (
    <box key={toast.nonce} className="toastWrap" style={{ right: px(96), top: screen.height - px(92) - height - px(44) }}>
      <box
        className="toast"
        style={{
          height,
          paddingLeft: px(20),
          paddingRight: px(24),
          borderRadius: px(8),
          borderWidth: strokeWidth(scale, 1.5),
          borderColor: color,
        }}
      >
        <box className="toastDot" style={{ width: dot, height: dot, marginRight: px(12), backgroundColor: color }} />
        <text className="toastText" style={{ fontSize: px(20) }}>
          {toast.message}
        </text>
      </box>
    </box>
  );
}
