import type { TZone } from "@/types/focus";
import { EMenuKey } from "@/types/input";
import { EEmptyPacksAction, EPacksHeadAction, ETexturePacksZone } from "@/types/texturePacks";
import type { TTexturePack, TTexturePackCommands, TTexturePacksFocus } from "@/types/texturePacks";
import { useUiSound } from "@/hooks";
import { useZoneFocus } from "@/hooks/input/useZoneFocus";
import { useMoveMode } from "@/hooks/lists/useMoveMode";

const headButtonCount = 2;
const emptyButtonCount = 2;

function packsZones(packCount: number): TZone<ETexturePacksZone>[] {
  return [
    { id: ETexturePacksZone.Head, count: headButtonCount, down: ETexturePacksZone.List },
    packCount === 0
      ? { id: ETexturePacksZone.List, count: emptyButtonCount, up: ETexturePacksZone.Head }
      : { id: ETexturePacksZone.List, count: packCount, vertical: true, up: ETexturePacksZone.Head },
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

  const pickUp = (row: number): void => {
    if (!packs[row] || !canMove) return;

    sound.click();
    move.start(row);
    zones.focus(ETexturePacksZone.List, row);
  };

  const drop = (): void => {
    if (!picked) return;

    if (move.index !== move.startIndex) commands.movePack(picked, move.index);
    commands.placed(picked, move.index);
    zones.focus(ETexturePacksZone.List, move.index);
    move.place();
  };

  const cancelMove = (): void => {
    sound.click();
    zones.focus(ETexturePacksZone.List, move.startIndex);
    move.cancel();
  };

  const toggleMove = (): void => {
    if (picked) drop();
    else pickUp(index);
  };

  const dragStart = (row: number): void => {
    if (picked || !canMove) return;

    move.startDrag(row);
    zones.focus(ETexturePacksZone.List, row);
  };

  const dragTo = (row: number): void => {
    if (move.dragging) move.moveTo(row);
  };

  const dragEnd = (): void => {
    if (move.dragging) drop();
  };

  const runHeadAction = (action: number): void => {
    if (action === EPacksHeadAction.Reload) commands.reload();
    else commands.openFolder();
  };

  const runEmptyAction = (action: number): void => {
    if (action === EEmptyPacksAction.OpenFolder) commands.openFolder();
    else commands.reload();
  };

  const confirm = (): void => {
    if (zones.zone === ETexturePacksZone.Head) runHeadAction(button);
    else if (!pack) runEmptyAction(button);
    else togglePack(index);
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
      else zones.focus(ETexturePacksZone.List);
    } else if (picked) pickedKey(key);
    else if (key === EMenuKey.Confirm) confirm();
    else if (key === EMenuKey.Extra && pack && zones.zone === ETexturePacksZone.List) pickUp(index);
    else zones.move(key);
  };

  return {
    packs,
    zone: zones.zone,
    index,
    button,
    pack,
    picked,
    moving: picked !== null && !move.dragging,
    canMove,
    focusZone,
    focusRow,
    togglePack,
    runHeadAction,
    runEmptyAction,
    shift,
    toggleMove,
    cancelMove,
    dragStart,
    dragTo,
    dragEnd,
    handleKey,
  };
}
