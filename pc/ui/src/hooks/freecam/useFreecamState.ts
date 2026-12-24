import { useState } from "react";
import { useBridgeEvent } from "@getcreact/creact";
import { EBridgeEvent } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";

export type TFreecamState = {
  active: boolean;
  x: number;
  y: number;
  z: number;
};

export function useFreecamState(): TFreecamState {
  const [state, setState] = useState<TFreecamState>({ active: false, x: 0, y: 0, z: 0 });

  useBridgeEvent<TEvent>((event) => {
    if (event.type === EBridgeEvent.FreecamState) setState({ active: event.active, x: event.x, y: event.y, z: event.z });
  });

  return state;
}

export function useFreecamActive(): boolean {
  const [active, setActive] = useState(false);

  useBridgeEvent<TEvent>((event) => {
    if (event.type === EBridgeEvent.FreecamState) setActive(event.active);
  });

  return active;
}
