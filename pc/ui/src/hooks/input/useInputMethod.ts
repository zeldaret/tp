import { useEffect, useRef, useState } from "react";
import { EBridgeQuery } from "@/types/bridge";
import { EInputMethod } from "@/types/input";
import type { TSourceKeyEvent } from "@/types/input";
import { useAppBridge } from "@/bridge/useAppBridge";

const keyboardKeys = new Set(["Return", "Keypad Enter", "Up", "Down", "Left", "Right", "Backspace", "Space", "Tab"]);
const padKeys = new Set(["Enter", "ArrowUp", "ArrowDown", "ArrowLeft", "ArrowRight", "GamepadAction"]);

function padFamily(name: string): EInputMethod {
  const lower = name.toLowerCase();
  if (/playstation|dualsense|dualshock|ps3|ps4|ps5|054c|sony/.test(lower)) return EInputMethod.PlayStation;
  if (/nintendo|switch|pro controller|joy-con|057e/.test(lower)) return EInputMethod.Nintendo;

  return EInputMethod.Xbox;
}

export function useInputMethod(): EInputMethod {
  const bridge = useAppBridge();
  const [method, setMethod] = useState(EInputMethod.Keyboard);
  const padRef = useRef(EInputMethod.Xbox);

  useEffect(() => {
    let alive = true;
    let shown = method;

    const show = (next: EInputMethod): void => {
      if (next === shown) return;

      shown = next;
      setMethod(next);
    };

    const readController = (): void => {
      bridge
        .query(EBridgeQuery.InputController, undefined)
        .then((controller) => {
          if (!alive || !controller.connected) return;

          padRef.current = padFamily(controller.name);
          show(padRef.current);
        })
        .catch(() => undefined);
    };

    const onKey = (event: TSourceKeyEvent): void => {
      const sourceKey = event.legacyKey ?? event.key;
      if (keyboardKeys.has(sourceKey)) {
        show(EInputMethod.Keyboard);
      } else if (padKeys.has(sourceKey)) {
        show(padRef.current);
        readController();
      }
    };

    readController();
    window.addEventListener("keydown", onKey);

    return () => {
      alive = false;
      window.removeEventListener("keydown", onKey);
    };
  }, [bridge]);

  return method;
}
