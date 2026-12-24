import { useEffect, useRef } from "react";
import { useBridgeEvent } from "@getcreact/creact";
import { EBridgeEvent } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";
import { EKeyLayer, EMenuKey } from "@/types/input";
import type { TKeyListener } from "@/types/input";
import { isTopListener } from "@/utils/input/isTopListener";
import { isTypingKey } from "@/utils/input/isTypingKey";

const navKeys: Readonly<Record<string, EMenuKey>> = {
  ArrowUp: EMenuKey.Up,
  ArrowDown: EMenuKey.Down,
  ArrowLeft: EMenuKey.Left,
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

const menuOwnedKeys: ReadonlySet<string> = new Set([" ", "Enter", "Tab", "Home", "End"]);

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
      if (isTypingKey(event)) return;

      const key = navKeys[event.key];
      if (key || menuOwnedKeys.has(event.key)) event.preventDefault();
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
