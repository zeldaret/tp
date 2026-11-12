import { useRef, useState } from "react";
import type { TZone, TZoneFocus } from "@/types/focus";
import { EMenuKey } from "@/types/input";
import { useUiSound } from "@/hooks";
import { clamp } from "@/utils/math/clamp";

function lastIndex<TZoneId extends string>(zone: TZone<TZoneId> | undefined): number {
  return Math.max(0, (zone?.count ?? 1) - 1);
}

function linkFor<TZoneId extends string>(zone: TZone<TZoneId>, key: EMenuKey): TZoneId | undefined {
  if (key === EMenuKey.Up) return zone.up;
  if (key === EMenuKey.Down) return zone.down;
  if (key === EMenuKey.Left) return zone.left;
  if (key === EMenuKey.Right) return zone.right;

  return undefined;
}

export function useZoneFocus<TZoneId extends string>(zones: readonly TZone<TZoneId>[], initial: TZoneId): TZoneFocus<TZoneId> {
  const sound = useUiSound();
  const [focused, setFocused] = useState({ zone: initial, index: 0 });
  const remembered = useRef(new Map<TZoneId, number>());

  const zoneOf = (id: TZoneId): TZone<TZoneId> | undefined => zones.find((zone) => zone.id === id);
  const current = zoneOf(focused.zone) ?? zones[0];
  const zone = current?.id ?? initial;
  const index = clamp(focused.index, 0, lastIndex(current));

  const indexOf = (id: TZoneId): number => clamp(id === zone ? index : (remembered.current.get(id) ?? 0), 0, lastIndex(zoneOf(id)));

  const focus = (id: TZoneId, next?: number): void => {
    const target = zoneOf(id);
    if (!target) return;

    const targetIndex = clamp(next ?? indexOf(id), 0, lastIndex(target));
    if (id === zone && targetIndex === index) return;

    remembered.current.set(zone, index);
    sound.hover();
    setFocused({ zone: id, index: targetIndex });
  };

  const move = (key: EMenuKey): void => {
    if (!current) return;

    const forward = current.vertical ? EMenuKey.Down : EMenuKey.Right;
    const backward = current.vertical ? EMenuKey.Up : EMenuKey.Left;
    if (key === forward && index < lastIndex(current)) focus(zone, index + 1);
    else if (key === backward && index > 0) focus(zone, index - 1);
    else {
      const link = linkFor(current, key);
      if (link) focus(link);
    }
  };

  return { zone, index, indexOf, focus, move };
}
