import { useBridgeEvent } from "@getcreact/creact";
import { EBridgeEvent } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";
import { EToastTone } from "@/types/toast";
import { useToast } from "@/hooks";
import { Toast } from "./Toast";

export function StartFailedToast() {
  const [toast, showToast] = useToast();

  useBridgeEvent<TEvent>((event) => {
    if (event.type === EBridgeEvent.StartFailed) showToast(event.message, EToastTone.Warn);
  });

  return <Toast toast={toast} />;
}
