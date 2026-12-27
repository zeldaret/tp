import { useState } from "react";
import { useBridgeEvent, useBridgeQuery } from "@getcreact/creact";
import { EBridgeEvent, EBridgeQuery } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";
import { ESetupStep } from "@/types/setup";
import type { TSetupState } from "@/types/setup";
import { useAppBridge } from "@/bridge/useAppBridge";

const inactive: TSetupState = { active: false, step: ESetupStep.Idle, path: "", isFolder: false, done: 0, total: 0, error: null };

export function useSetupState(): TSetupState | null {
  const bridge = useAppBridge();
  const query = useBridgeQuery(bridge, EBridgeQuery.SetupState);
  const [pushed, setPushed] = useState<TSetupState | null>(null);

  useBridgeEvent<TEvent>((event) => {
    if (event.type === EBridgeEvent.SetupChanged) setPushed(event);
  });

  if (pushed) return pushed;
  if (query.status === "error") return inactive;

  return query.data;
}
