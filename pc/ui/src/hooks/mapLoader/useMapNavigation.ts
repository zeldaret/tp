import { useState } from "react";
import { EMenuKey } from "@/types/input";
import { EMapLoaderTab, EMapZone } from "@/types/mapLoader";
import type { TMapFocus, TMapNavigation } from "@/types/mapLoader";
import { useMenuKeys, useUiSound } from "@/hooks";
import { customWarpFields } from "@/parts/pause/mapLoader/customWarpFields";
import { useMapLoader } from "./useMapLoader";

const warpIndex = customWarpFields.length;

function neighbour<T>(list: readonly T[], current: T | null, delta: number): T | undefined {
  const index = current === null ? -1 : list.indexOf(current);
  if (index < 0) return list[0];

  return list[(index + delta + list.length) % list.length];
}

export function useMapNavigation(tab: EMapLoaderTab, onTab: (tab: EMapLoaderTab) => void, onClose: () => void): TMapNavigation {
  const { stages, rooms, cutscenes } = useMapLoader();
  const sound = useUiSound();
  const [focus, setFocus] = useState<TMapFocus>({ zone: EMapZone.Primary, footer: warpIndex });

  const point = (zone: EMapZone, footer = warpIndex): void => setFocus({ zone, footer });

  const move = (zone: EMapZone, footer = warpIndex): void => {
    sound.hover();
    point(zone, footer);
  };

  const switchTab = (next: EMapLoaderTab): void => {
    if (next === tab) return;

    sound.hover();
    point(EMapZone.Primary);
    onTab(next);
  };

  const layers = rooms.selected?.layers ?? [];
  const selectedLayer = layers.find((layer) => layer.layerNo === rooms.target.layer) ?? null;

  const stepList = (delta: number): void => {
    if (tab === EMapLoaderTab.Cutscenes) {
      const next = neighbour(cutscenes.list, cutscenes.selected, delta);
      if (next) cutscenes.select(next);
    } else if (focus.zone === EMapZone.Layers) {
      const next = neighbour(layers, selectedLayer, delta);
      if (next) rooms.selectLayer(next);
    } else if (focus.zone === EMapZone.Rooms) {
      const next = neighbour(rooms.list, rooms.selected, delta);
      if (next) rooms.select(next);
    } else {
      const next = neighbour(stages.groups.flatMap((group) => group.stages), stages.selected, delta);
      if (next) stages.select(next);
    }
    sound.hover();
  };

  const forward = (): void => {
    if (tab === EMapLoaderTab.Stages && focus.zone === EMapZone.Primary && rooms.list.length > 0) move(EMapZone.Rooms);
    else if (tab === EMapLoaderTab.Stages && focus.zone === EMapZone.Rooms && layers.length > 0) move(EMapZone.Layers);
    else move(EMapZone.Footer);
  };

  const back = (): void => {
    if (focus.zone === EMapZone.Footer && tab === EMapLoaderTab.Stages && layers.length > 0) move(EMapZone.Layers);
    else if ((focus.zone === EMapZone.Footer || focus.zone === EMapZone.Layers) && tab === EMapLoaderTab.Stages && rooms.list.length > 0) move(EMapZone.Rooms);
    else if (focus.zone !== EMapZone.Primary) move(EMapZone.Primary);
    else onClose();
  };

  const footerKey = (key: EMenuKey): void => {
    const field = tab === EMapLoaderTab.Stages ? customWarpFields[focus.footer]?.field : undefined;

    if (key === EMenuKey.Confirm) {
      sound.click();
      if (tab === EMapLoaderTab.Cutscenes) cutscenes.play();
      else if (!field && stages.selected) rooms.warp();
      else if (field) rooms.step(field, 1);
    } else if (field && (key === EMenuKey.Up || key === EMenuKey.Down)) {
      sound.hover();
      rooms.step(field, key === EMenuKey.Up ? 1 : -1);
    } else if (key === EMenuKey.Up) {
      back();
    } else if (tab === EMapLoaderTab.Stages && key === EMenuKey.Left) {
      if (focus.footer > 0) move(EMapZone.Footer, focus.footer - 1);
    } else if (tab === EMapLoaderTab.Stages && key === EMenuKey.Right) {
      if (focus.footer < warpIndex) move(EMapZone.Footer, focus.footer + 1);
    } else if (key === EMenuKey.Left) {
      back();
    }
  };

  useMenuKeys(true, (key) => {
    if (key === EMenuKey.Back) back();
    else if (key === EMenuKey.Prev) switchTab(EMapLoaderTab.Stages);
    else if (key === EMenuKey.Next) switchTab(EMapLoaderTab.Cutscenes);
    else if (focus.zone === EMapZone.Footer) footerKey(key);
    else if (key === EMenuKey.Up) stepList(-1);
    else if (key === EMenuKey.Down) stepList(1);
    else if (key === EMenuKey.Confirm || key === EMenuKey.Right) forward();
    else if (key === EMenuKey.Left && focus.zone === EMapZone.Layers) move(EMapZone.Rooms);
    else if (key === EMenuKey.Left && focus.zone === EMapZone.Rooms) move(EMapZone.Primary);
  });

  return { focus, point };
}
