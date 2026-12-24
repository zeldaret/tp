import { useEffect, useRef } from "react";
import { useBridgeEvent } from "@getcreact/creact";
import { EBridgeEvent } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";

const PASSIVE_KEYS = /^(F\d+|Tab|PrintScreen|Shift|Control|Alt|AltGraph|Meta)$/;

export function useAnyKey(enabled: boolean, onPress: () => void): void {
  const handlerRef = useRef(onPress);
  handlerRef.current = onPress;
  const enabledRef = useRef(enabled);
  enabledRef.current = enabled;

  useBridgeEvent<TEvent>((event) => {
    if (!enabledRef.current) return;

    if (event.type === EBridgeEvent.InputConfirm || event.type === EBridgeEvent.InputEscape) handlerRef.current();
  });

  useEffect(() => {
    if (!enabled) return;

    const listener = (event: KeyboardEvent): void => {
      if (!PASSIVE_KEYS.test(event.key)) handlerRef.current();
    };

    window.addEventListener("keydown", listener);

    return () => window.removeEventListener("keydown", listener);
  }, [enabled]);
}
