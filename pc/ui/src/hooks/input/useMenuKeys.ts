import { useEffect, useRef } from "react";
import { useBridgeEvent } from "creact";
import { EBridgeEvent } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";
import { EKeyLayer, EMenuKey } from "@/types/input";
import type { TKeyListener } from "@/types/input";
import { isTopListener } from "@/utils/input/isTopListener";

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
  q: EMenuKey.Prev,
  Q: EMenuKey.Prev,
  PageUp: EMenuKey.Prev,
  e: EMenuKey.Next,
  E: EMenuKey.Next,
  PageDown: EMenuKey.Next,
  r: EMenuKey.Extra,
  R: EMenuKey.Extra,
};

const eventKeys: Readonly<Partial<Record<EBridgeEvent, EMenuKey>>> = {
  [EBridgeEvent.InputConfirm]: EMenuKey.Confirm,
  [EBridgeEvent.InputEscape]: EMenuKey.Back,
  [EBridgeEvent.InputPrev]: EMenuKey.Prev,
  [EBridgeEvent.InputNext]: EMenuKey.Next,
  [EBridgeEvent.InputExtra]: EMenuKey.Extra,
};

const listeners: TKeyListener[] = [];
let nextListenerId = 0;

export function pressMenuKey(key: EMenuKey): void {
  listeners.find((listener) => isTopListener(listeners, listener))?.press(key);
}

export function useMenuKeys(enabled: boolean, onKey: (key: EMenuKey) => void, layer = EKeyLayer.Page): void {
  const handlerRef = useRef(onKey);
  handlerRef.current = onKey;
  const listenerRef = useRef<TKeyListener | null>(null);

  const deliver = (key: EMenuKey): void => {
    const listener = listenerRef.current;
    if (listener && isTopListener(listeners, listener)) handlerRef.current(key);
  };

  useBridgeEvent<TEvent>((event) => {
    const key = eventKeys[event.type];
    if (key) deliver(key);
  });

  useEffect(() => {
    if (!enabled) return;

    const listener: TKeyListener = { id: ++nextListenerId, layer, press: (key) => handlerRef.current(key) };
    listeners.push(listener);
    listenerRef.current = listener;

    const onKeyDown = (event: KeyboardEvent): void => {
      const key = navKeys[event.key];
      if (key) deliver(key);
    };

    window.addEventListener("keydown", onKeyDown);

    return () => {
      window.removeEventListener("keydown", onKeyDown);
      listeners.splice(listeners.indexOf(listener), 1);
      listenerRef.current = null;
    };
  }, [enabled, layer]);
}

export function useExtraRelease(onRelease: () => void): void {
  const handlerRef = useRef(onRelease);
  handlerRef.current = onRelease;

  useBridgeEvent<TEvent>((event) => {
    if (event.type === EBridgeEvent.InputExtraRelease) handlerRef.current();
  });

  useEffect(() => {
    const onKeyUp = (event: KeyboardEvent): void => {
      if (navKeys[event.key] === EMenuKey.Extra) handlerRef.current();
    };

    window.addEventListener("keyup", onKeyUp);

    return () => window.removeEventListener("keyup", onKeyUp);
  }, []);
}
