import { useEffect, useState } from "react";
import { EMenuKey } from "@/types/input";
import { EModsZone } from "@/types/mods";
import type { TMod, TModCommands, TModsFocus, TPickedMod } from "@/types/mods";
import { useUiSound } from "@/hooks";
import { clamp } from "@/utils/math/clamp";
import { moveItem } from "@/utils/mods/moveItem";

export function useModsFocus(source: TMod[] | null, commands: TModCommands): TModsFocus {
  const sound = useUiSound();
  const [edited, setEdited] = useState<TMod[] | null>(null);
  const [zone, setZone] = useState(EModsZone.List);
  const [row, setRow] = useState(0);
  const [picked, setPicked] = useState<TPickedMod | null>(null);

  useEffect(() => {
    setEdited(null);
    setPicked(null);
  }, [source]);

  const mods = edited ?? source ?? [];
  const index = clamp(row, 0, Math.max(0, mods.length - 1));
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
    if (!entry || picked) return;

    setEdited(mods.map((item, position) => (position === target ? { ...item, enabled: !item.enabled } : item)));
    commands.toggle(entry);
  };

  const shift = (from: number, delta: number): boolean => {
    const to = from + delta;
    if (to < 0 || to >= mods.length) return false;

    sound.hover();
    setEdited(moveItem(mods, from, to));
    setRow(to);

    return true;
  };

  const nudge = (from: number, delta: number): void => {
    const entry = mods[from];
    if (picked) {
      if (from === index) shift(from, delta);
      return;
    }
    if (!entry || !shift(from, delta)) return;

    setZone(EModsZone.List);
    commands.move(entry, from + delta);
  };

  const pickUp = (): void => {
    if (!mod || !canMove) return;

    sound.click();
    setPicked({ id: mod.id, original: mods });
    setZone(EModsZone.List);
  };

  const drop = (): void => {
    if (!picked || !mod) return;

    const start = picked.original.findIndex((item) => item.id === picked.id);
    setPicked(null);
    if (start !== index) commands.move(mod, index);
    commands.placed(mod, index);
  };

  const cancelPick = (): void => {
    if (!picked) return;

    sound.click();
    setEdited(picked.original);
    setRow(Math.max(0, picked.original.findIndex((item) => item.id === picked.id)));
    setPicked(null);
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
    if (key === EMenuKey.Up) shift(index, -1);
    else if (key === EMenuKey.Down) shift(index, 1);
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
