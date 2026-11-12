import type { TZone } from "@/types/focus";
import { EMenuKey } from "@/types/input";
import { EModsZone } from "@/types/mods";
import type { TMod, TModCommands, TModsFocus } from "@/types/mods";
import { useUiSound } from "@/hooks";
import { useZoneFocus } from "@/hooks/input/useZoneFocus";
import { useMoveMode } from "@/hooks/lists/useMoveMode";

function modsZones(modCount: number): TZone<EModsZone>[] {
  const hasMods = modCount > 0;

  return [
    { id: EModsZone.Head, count: 1, down: EModsZone.List },
    { id: EModsZone.List, count: Math.max(1, modCount), vertical: true, up: EModsZone.Head, right: hasMods ? EModsZone.Actions : undefined },
    { id: EModsZone.Actions, count: 1, left: EModsZone.List, up: EModsZone.Head },
  ];
}

export function useModsFocus(source: TMod[] | null, commands: TModCommands): TModsFocus {
  const sound = useUiSound();
  const move = useMoveMode(source);
  const mods = move.items;
  const picked = move.picked;
  const zones = useZoneFocus(modsZones(mods.length), EModsZone.List);
  const index = picked ? move.index : zones.indexOf(EModsZone.List);
  const mod = mods[index];
  const canMove = mods.length > 1;

  const focusZone = (zone: EModsZone): void => {
    if (!picked) zones.focus(zone);
  };

  const focusRow = (row: number): void => {
    if (!picked) zones.focus(EModsZone.List, row);
  };

  const toggle = (row: number): void => {
    const entry = mods[row];
    if (entry && !picked) commands.toggle(entry);
  };

  const shift = (delta: number): void => {
    const to = index + delta;
    if (to < 0 || to >= mods.length) return;

    sound.hover();
    move.shift(delta);
  };

  const nudge = (from: number, delta: number): void => {
    const entry = mods[from];
    const to = from + delta;
    if (picked) {
      if (from === index) shift(delta);
      return;
    }
    if (!entry || to < 0 || to >= mods.length) return;

    move.reorder(from, to);
    zones.focus(EModsZone.List, to);
    commands.move(entry, to);
  };

  const pickUp = (): void => {
    if (!mod || !canMove) return;

    sound.click();
    move.start(index);
    zones.focus(EModsZone.List, index);
  };

  const drop = (): void => {
    if (!picked) return;

    if (move.index !== move.startIndex) commands.move(picked, move.index);
    commands.placed(picked, move.index);
    zones.focus(EModsZone.List, move.index);
    move.place();
  };

  const cancelPick = (): void => {
    sound.click();
    zones.focus(EModsZone.List, move.startIndex);
    move.cancel();
  };

  const pressAction = (): void => {
    if (picked) drop();
    else pickUp();
  };

  const confirm = (): void => {
    if (zones.zone === EModsZone.Head) commands.openFolder();
    else if (zones.zone === EModsZone.Actions) pressAction();
    else if (mod) toggle(index);
    else commands.openFolder();
  };

  const pickedKey = (key: EMenuKey): void => {
    if (key === EMenuKey.Up) shift(-1);
    else if (key === EMenuKey.Down) shift(1);
    else if (key === EMenuKey.Confirm || key === EMenuKey.Extra) drop();
  };

  const handleKey = (key: EMenuKey): void => {
    if (key === EMenuKey.Back) {
      if (picked) cancelPick();
      else zones.focus(EModsZone.List);
    } else if (picked) pickedKey(key);
    else if (key === EMenuKey.Confirm) confirm();
    else if (key === EMenuKey.Extra && zones.zone !== EModsZone.Head) pickUp();
    else zones.move(key);
  };

  return { mods, zone: zones.zone, index, mod, picked, canMove, focusZone, focusRow, toggle, nudge, pressAction, handleKey };
}
