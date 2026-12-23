import { useState } from "react";
import { EMenuKey } from "@/types/input";
import { ESettingKind, ESettingsZone } from "@/types/settings";
import type { TControlsItem, TSettings, TSettingsFocus, TSettingValue, TValueItem } from "@/types/settings";
import { useUiSound } from "@/hooks";
import { nextRow } from "@/utils/settings/nextRow";
import { stepSetting } from "@/utils/settings/stepSetting";
import { useSettingConfirm } from "./useSettingConfirm";
import { useSettingPeek } from "./useSettingPeek";

export function useSettingsFocus(settings: TSettings): TSettingsFocus {
  const sound = useUiSound();
  const [chosenCategory, setChosenCategory] = useState(0);
  const [zone, setZone] = useState(ESettingsZone.Rows);
  const [chosenRow, setChosenRow] = useState<number | null>(null);
  const [followFocus, setFollowFocus] = useState(false);

  const categories = settings.schema ?? [];
  const categoryIndex = Math.min(chosenCategory, Math.max(0, categories.length - 1));
  const category = categories[categoryIndex];
  const items = category?.items ?? [];
  const rowIndex = chosenRow ?? nextRow(items, -1, 1);
  const rowItem = items[rowIndex];
  const focusedItem = zone === ESettingsZone.Rows && rowItem && rowItem.kind !== ESettingKind.Header ? rowItem : undefined;
  const confirm = useSettingConfirm(settings, focusedItem);
  const peek = useSettingPeek(focusedItem);
  const [controls, setControls] = useState<TControlsItem | null>(null);

  const switchCategory = (index: number): void => {
    if (categories.length < 2) return;

    const next = (index + categories.length) % categories.length;
    if (next === categoryIndex) return;

    sound.hover();
    setChosenCategory(next);
    setChosenRow(null);
  };

  const focusZone = (next: ESettingsZone): void => {
    if (next === zone) return;

    sound.hover();
    setZone(next);
  };

  const focusRow = (index: number): void => {
    if (zone === ESettingsZone.Rows && index === rowIndex) return;

    sound.hover();
    setZone(ESettingsZone.Rows);
    setChosenRow(index);
  };

  const hoverRow = (index: number): void => {
    if (followFocus) setFollowFocus(false);
    focusRow(index);
  };

  const stepRow = (index: number): void => {
    setFollowFocus(true);
    focusRow(index);
  };

  const selectTab = (index: number): void => {
    switchCategory(index);
    setZone(ESettingsZone.Tabs);
  };

  const change = (item: TValueItem, value: TSettingValue): void => {
    if (!peek.dragging) sound.click();
    if (item.kind === ESettingKind.Controls) {
      setControls(item);
      return;
    }

    if (item.confirm) {
      confirm.choose(item, value);
      return;
    }

    settings.set(item.id, value);
    peek.show(item);
  };

  const stepFocused = (delta: number): void => {
    if (!focusedItem) return;

    const current = confirm.shownValues[focusedItem.id];
    const next = stepSetting(focusedItem, current, delta);
    if (next !== undefined && next !== current) change(focusedItem, next);
  };

  const tabsKey = (key: EMenuKey): void => {
    if (key === EMenuKey.Left) switchCategory(categoryIndex - 1);
    else if (key === EMenuKey.Right) switchCategory(categoryIndex + 1);
    else if (key === EMenuKey.Down || key === EMenuKey.Confirm) focusZone(ESettingsZone.Rows);
  };

  const rowsKey = (key: EMenuKey): void => {
    if (key === EMenuKey.Up) {
      const previous = nextRow(items, rowIndex, -1);
      if (previous < 0) focusZone(ESettingsZone.Tabs);
      else stepRow(previous);
    } else if (key === EMenuKey.Down) {
      const following = nextRow(items, rowIndex, 1);
      if (following >= 0) stepRow(following);
    } else if (key === EMenuKey.Left) stepFocused(-1);
    else if (key === EMenuKey.Right) stepFocused(1);
    else if (key === EMenuKey.Confirm && focusedItem?.kind === ESettingKind.Controls) change(focusedItem, "");
    else if (key === EMenuKey.Confirm && focusedItem?.kind !== ESettingKind.Slider) stepFocused(1);
  };

  const handleKey = (key: EMenuKey): void => {
    if (!category) return;

    if (key === EMenuKey.Prev) switchCategory(categoryIndex - 1);
    else if (key === EMenuKey.Next) switchCategory(categoryIndex + 1);
    else if (zone === ESettingsZone.Tabs) tabsKey(key);
    else rowsKey(key);
  };

  return { categories, categoryIndex, category, zone, rowIndex, followFocus, focusedItem, selectTab, hoverRow, peek, confirm, change, handleKey, controls, closeControls: () => setControls(null) };
}
