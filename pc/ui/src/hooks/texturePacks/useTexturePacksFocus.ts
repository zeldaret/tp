import type { TZone } from "@/types/focus";
import { EMenuKey } from "@/types/input";
import { EEmptyPacksAction, ETexturePackAction, ETexturePacksZone } from "@/types/texturePacks";
import type { TTexturePack, TTexturePackCommands, TTexturePacksFocus } from "@/types/texturePacks";
import { useUiSound } from "@/hooks";
import { useZoneFocus } from "@/hooks/input/useZoneFocus";
import { useMoveMode } from "@/hooks/lists/useMoveMode";

const emptyButtonCount = 2;
const actionButtonCount = 3;

function packsZones(packCount: number): TZone<ETexturePacksZone>[] {
  const head: TZone<ETexturePacksZone> = { id: ETexturePacksZone.Head, count: 1, down: ETexturePacksZone.List };
  if (packCount === 0) return [head, { id: ETexturePacksZone.List, count: emptyButtonCount, up: ETexturePacksZone.Head }];

  return [
    head,
    { id: ETexturePacksZone.List, count: packCount, vertical: true, up: ETexturePacksZone.Head, right: ETexturePacksZone.Actions },
    { id: ETexturePacksZone.Actions, count: actionButtonCount, left: ETexturePacksZone.List, up: ETexturePacksZone.List },
  ];
}

export function useTexturePacksFocus(source: TTexturePack[] | null, commands: TTexturePackCommands): TTexturePacksFocus {
  const sound = useUiSound();
  const move = useMoveMode(source);
  const packs = move.items;
  const picked = move.picked;
  const zones = useZoneFocus(packsZones(packs.length), ETexturePacksZone.List);
  const index = picked ? move.index : zones.indexOf(ETexturePacksZone.List);
  const pack = packs[index];
  const button = zones.index;
  const canMove = packs.length > 1;

  const focusZone = (zone: ETexturePacksZone, next?: number): void => {
    if (!picked) zones.focus(zone, next);
  };

  const focusRow = (row: number): void => {
    if (!picked) zones.focus(ETexturePacksZone.List, row);
  };

  const togglePack = (row: number): void => {
    const entry = packs[row];
    if (entry && !picked) commands.togglePack(entry);
  };

  const shift = (delta: number): void => {
    const to = index + delta;
    if (to < 0 || to >= packs.length) return;

    sound.hover();
    move.shift(delta);
  };

  const pickUp = (): void => {
    if (!pack || !canMove) return;

    sound.click();
    move.start(index);
    zones.focus(ETexturePacksZone.List, index);
  };

  const drop = (): void => {
    if (!picked) return;

    if (move.index !== move.startIndex) commands.movePack(picked, move.index);
    commands.placed(picked, move.index);
    zones.focus(ETexturePacksZone.List, move.index);
    move.place();
  };

  const cancelPick = (): void => {
    sound.click();
    zones.focus(ETexturePacksZone.List, move.startIndex);
    move.cancel();
  };

  const runAction = (action: number): void => {
    if (!pack) {
      if (action === EEmptyPacksAction.OpenFolder) commands.openFolder();
      else commands.reload();
    } else if (action === ETexturePackAction.Order) {
      if (picked) drop();
      else pickUp();
    } else if (action === ETexturePackAction.Power) {
      commands.togglePower();
    } else {
      commands.reload();
    }
  };

  const confirm = (): void => {
    if (zones.zone === ETexturePacksZone.Head) commands.openFolder();
    else if (zones.zone === ETexturePacksZone.Actions || !pack) runAction(button);
    else togglePack(index);
  };

  const pickedKey = (key: EMenuKey): void => {
    if (key === EMenuKey.Up) shift(-1);
    else if (key === EMenuKey.Down) shift(1);
    else if (key === EMenuKey.Confirm || key === EMenuKey.Extra) drop();
  };

  const handleKey = (key: EMenuKey): void => {
    if (key === EMenuKey.Back) {
      if (picked) cancelPick();
      else zones.focus(ETexturePacksZone.List);
    } else if (picked) pickedKey(key);
    else if (key === EMenuKey.Confirm) confirm();
    else if (key === EMenuKey.Extra && pack && zones.zone !== ETexturePacksZone.Head) pickUp();
    else zones.move(key);
  };

  return { packs, zone: zones.zone, index, button, pack, picked, canMove, focusZone, focusRow, togglePack, runAction, handleKey };
}
