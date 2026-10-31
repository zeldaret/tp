import { useEffect, useRef } from "react";
import { useBridgeEvent } from "creact";
import { EBridgeEvent } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";
import { EMenuKey } from "@/types/input";

const navKeys: Readonly<Record<string, EMenuKey>> = {
  Up: EMenuKey.Up,
  ArrowUp: EMenuKey.Up,
  Down: EMenuKey.Down,
  ArrowDown: EMenuKey.Down,
  Left: EMenuKey.Left,
  ArrowLeft: EMenuKey.Left,
  Right: EMenuKey.Right,
  ArrowRight: EMenuKey.Right,
  Escape: EMenuKey.Back,
  Backspace: EMenuKey.Back,
};

export function useMenuKeys(enabled: boolean, onKey: (key: EMenuKey) => void): void {
  const handlerRef = useRef(onKey);
  handlerRef.current = onKey;
  const enabledRef = useRef(enabled);
  enabledRef.current = enabled;

  useBridgeEvent<TEvent>((event) => {
    if (!enabledRef.current) return;

    if (event.type === EBridgeEvent.InputConfirm) handlerRef.current(EMenuKey.Confirm);
    else if (event.type === EBridgeEvent.InputEscape) handlerRef.current(EMenuKey.Back);
  });

  useEffect(() => {
    if (!enabled) return;

    const listener = (event: KeyboardEvent): void => {
      const key = navKeys[event.key];
      if (key) handlerRef.current(key);
    };

    window.addEventListener("keydown", listener);

    return () => window.removeEventListener("keydown", listener);
  }, [enabled]);
}
