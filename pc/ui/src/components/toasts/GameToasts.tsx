import { useBridgeEvent } from "@getcreact/creact";
import { EBridgeEvent } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";
import { EToastTone } from "@/types/toast";
import { useGameToasts, useSettings, useUiScale } from "@/hooks";
import { thumbnailSource } from "@/utils/screenshots/thumbnailSource";
import { GameToastCard } from "./GameToastCard";
import "./gameToasts.css";

const toneColors: Readonly<Record<EToastTone, string>> = {
  [EToastTone.Info]: "#e8c15a",
  [EToastTone.Success]: "#b6d97c",
  [EToastTone.Warn]: "#e0957a",
};
const textHeight = 68;
const imageHeight = 96;
const slotGap = 10;
const stackWidth = 480;

export function GameToasts() {
  const { px } = useUiScale();
  const settings = useSettings();
  const [toasts, showToast] = useGameToasts();

  useBridgeEvent<TEvent>((event) => {
    if (event.type === EBridgeEvent.ControllerConnected) {
      showToast({ title: "Controller connected", detail: event.name, color: toneColors[EToastTone.Success] });
    } else if (event.type === EBridgeEvent.ControllerDisconnected) {
      showToast({ title: "Controller disconnected", detail: event.name, color: toneColors[EToastTone.Warn] });
    } else if (event.type === EBridgeEvent.ScreenshotSaved) {
      showToast({ title: "Screenshot saved", image: thumbnailSource(event.file), color: toneColors[EToastTone.Info] });
    } else if (event.type === EBridgeEvent.ModToast) {
      showToast({ title: event.title, detail: event.detail, color: toneColors[event.tone] });
    }
  });

  if (toasts.length === 0) return null;

  const belowFps = Boolean(settings.values["display.fps_counter"]);
  let nextTop = 0;
  const slots = toasts.map((toast) => {
    const height = toast.image ? imageHeight : textHeight;
    const top = nextTop;
    nextTop += height + slotGap;
    return { toast, top, height };
  });

  return (
    <box className="gameToastStack" style={{ top: px(belowFps ? 60 : 24), right: px(24), width: px(stackWidth), height: px(nextTop) }}>
      {slots.map(({ toast, top, height }) => (
        <box key={toast.id} className="gameToastSlot" style={{ top: px(top) }}>
          <GameToastCard toast={toast} height={px(height)} />
        </box>
      ))}
    </box>
  );
}
