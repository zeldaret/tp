import { useState } from "react";
import { EMenuKey } from "@/types/input";
import { EModsZone } from "@/types/mods";
import type { TMod, TModCommands, TModsFocus } from "@/types/mods";
import { useUiSound } from "@/hooks";
import { useMoveMode } from "@/hooks/lists/useMoveMode";
import { clamp } from "@/utils/math/clamp";

export function useModsFocus(source: TMod[] | null, commands: TModCommands): TModsFocus {
  const sound = useUiSound();
  const move = useMoveMode(source);
  const [zone, setZone] = useState(EModsZone.List);
  const [row, setRow] = useState(0);

  const mods = move.items;
  const picked = move.picked;
  const index = picked ? move.index : clamp(row, 0, Math.max(0, mods.length - 1));
  const mod = mods[index];
  const canMove = mods.length > 1;

  const focusZone = (next: EModsZone): void => {
    if (picked || next === zone) return;

    sound.hover();
    setZone(next);
  };

  const focusRow = (next: number): void => {
    if (picked || (zone === EModsZone.List && next === index)) return;

    sound.hover();
    setZone(EModsZone.List);
    setRow(next);
  };

  const toggle = (target: number): void => {
    const entry = mods[target];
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

    sound.hover();
    move.reorder(from, to);
    setZone(EModsZone.List);
    setRow(to);
    commands.move(entry, to);
  };

  const pickUp = (): void => {
    if (!mod || !canMove) return;

    sound.click();
    move.start(index);
    setZone(EModsZone.List);
  };

  const drop = (): void => {
    if (!picked) return;

    if (move.index !== move.startIndex) commands.move(picked, move.index);
    commands.placed(picked, move.index);
    setRow(move.index);
    move.place();
  };

  const cancelPick = (): void => {
    if (!picked) return;

    sound.click();
    setRow(move.startIndex);
    move.cancel();
  };

  const pressAction = (): void => {
    if (picked) drop();
    else pickUp();
  };

  const headKey = (key: EMenuKey): void => {
    if (key === EMenuKey.Confirm) commands.openFolder();
    else if (key === EMenuKey.Down) focusZone(EModsZone.List);
  };

  const actionKey = (key: EMenuKey): void => {
    if (key === EMenuKey.Left) focusZone(EModsZone.List);
    else if (key === EMenuKey.Up) focusZone(EModsZone.Head);
    else if (key === EMenuKey.Confirm) pressAction();
    else if (key === EMenuKey.Extra) pickUp();
  };

  const pickedKey = (key: EMenuKey): void => {
    if (key === EMenuKey.Up) shift(-1);
    else if (key === EMenuKey.Down) shift(1);
    else if (key === EMenuKey.Confirm || key === EMenuKey.Extra) drop();
  };

  const listKey = (key: EMenuKey): void => {
    if (!mod) {
      if (key === EMenuKey.Up) focusZone(EModsZone.Head);
      else if (key === EMenuKey.Confirm) commands.openFolder();
    } else if (key === EMenuKey.Up) {
      if (index === 0) focusZone(EModsZone.Head);
      else focusRow(index - 1);
    } else if (key === EMenuKey.Down) {
      if (index < mods.length - 1) focusRow(index + 1);
    } else if (key === EMenuKey.Right) focusZone(EModsZone.Actions);
    else if (key === EMenuKey.Confirm) toggle(index);
    else if (key === EMenuKey.Extra) pickUp();
  };

  const handleKey = (key: EMenuKey): void => {
    if (key === EMenuKey.Back) {
      if (picked) cancelPick();
      else focusZone(EModsZone.List);
    } else if (picked) pickedKey(key);
    else if (zone === EModsZone.Head) headKey(key);
    else if (zone === EModsZone.Actions) actionKey(key);
    else listKey(key);
  };

  return { mods, zone, index, mod, picked, canMove, focusZone, focusRow, toggle, nudge, pressAction, handleKey };
}
