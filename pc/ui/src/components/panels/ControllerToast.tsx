import { useBridgeEvent } from "@getcreact/creact";
import { EBridgeEvent } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";
import { useToast } from "@/hooks";
import { Toast } from "./Toast";

export function ControllerToast() {
  const [toast, showToast] = useToast();

  useBridgeEvent<TEvent>((event) => {
    if (event.type === EBridgeEvent.ControllerConnected) showToast(event.name ? `${event.name} connected` : "Controller connected");
  });

  return <Toast toast={toast} />;
}
