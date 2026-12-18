import { useEffect, useRef } from "react";
import type { TZone } from "@/types/focus";
import { EMenuKey } from "@/types/input";
import { EModsHeadAction, EModsZone } from "@/types/mods";
import type { TMod, TModCommands, TModsFocus } from "@/types/mods";
import { useExtraRelease, useUiSound } from "@/hooks";
import { useZoneFocus } from "@/hooks/input/useZoneFocus";
import { useMoveMode } from "@/hooks/lists/useMoveMode";

const headButtonCount = 3;
const holdMs = 450;

function modsZones(modCount: number): TZone<EModsZone>[] {
  return [
    { id: EModsZone.Head, count: headButtonCount, down: EModsZone.List },
    { id: EModsZone.List, count: Math.max(1, modCount), vertical: true, up: EModsZone.Head },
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
  const button = zones.index;
  const canMove = mods.length > 1;
  const hold = useRef<{ timer: ReturnType<typeof setTimeout>; row: number } | null>(null);

  const cancelHold = (): { row: number } | null => {
    const pending = hold.current;
    if (!pending) return null;

    clearTimeout(pending.timer);
    hold.current = null;
    return pending;
  };

  useEffect(() => () => void cancelHold(), []);

  const focusZone = (zone: EModsZone, next?: number): void => {
    if (!picked) zones.focus(zone, next);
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

  const pickUp = (row: number): void => {
    if (!mods[row] || !canMove) return;

    sound.click();
    move.start(row);
    zones.focus(EModsZone.List, row);
  };

  const drop = (): void => {
    if (!picked) return;

    if (move.index !== move.startIndex) commands.move(picked, move.index);
    commands.placed(picked, move.index);
    zones.focus(EModsZone.List, move.index);
    move.place();
  };

  const cancelMove = (): void => {
    sound.click();
    zones.focus(EModsZone.List, move.startIndex);
    move.cancel();
  };

  const toggleMove = (): void => {
    if (picked) drop();
    else pickUp(index);
  };

  const openMenu = (row: number): void => {
    if (mods[row]?.hasPanel) commands.openMenu(mods[row]);
  };

  const dragStart = (row: number): void => {
    if (picked || !canMove) return;

    move.startDrag(row);
    zones.focus(EModsZone.List, row);
  };

  const dragTo = (row: number): void => {
    if (move.dragging) move.moveTo(row);
  };

  const dragEnd = (): void => {
    if (move.dragging) drop();
  };

  const runHeadAction = (action: number): void => {
    if (action === EModsHeadAction.Browse) commands.browse();
    else if (action === EModsHeadAction.Reload) commands.reload();
    else commands.openFolder();
  };

  const startHold = (row: number): void => {
    if (hold.current) return;

    hold.current = {
      row,
      timer: setTimeout(() => {
        hold.current = null;
        pickUp(row);
      }, holdMs),
    };
  };

  useExtraRelease(() => {
    const pending = cancelHold();
    if (pending) openMenu(pending.row);
  });

  const confirm = (): void => {
    if (zones.zone === EModsZone.Head) runHeadAction(button);
    else if (mod) toggle(index);
    else commands.openFolder();
  };

  const pickedKey = (key: EMenuKey): void => {
    if (key === EMenuKey.Up) shift(-1);
    else if (key === EMenuKey.Down) shift(1);
    else if (key === EMenuKey.Confirm || key === EMenuKey.Extra) drop();
  };

  const handleKey = (key: EMenuKey): void => {
    if (move.dragging) return;

    if (key === EMenuKey.Back) {
      if (picked) cancelMove();
      else zones.focus(EModsZone.List);
    } else if (picked) pickedKey(key);
    else if (key === EMenuKey.Confirm) confirm();
    else if (key === EMenuKey.Extra && zones.zone === EModsZone.List && mod?.hasPanel) startHold(index);
    else if (key === EMenuKey.Extra && zones.zone === EModsZone.List) pickUp(index);
    else zones.move(key);
  };

  return {
    mods,
    zone: zones.zone,
    index,
    button,
    mod,
    picked,
    moving: picked !== null && !move.dragging,
    canMove,
    focusZone,
    focusRow,
    toggle,
    runHeadAction,
    shift,
    toggleMove,
    cancelMove,
    openMenu,
    dragStart,
    dragTo,
    dragEnd,
    handleKey,
  };
}
