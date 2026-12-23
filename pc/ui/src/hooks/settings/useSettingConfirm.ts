import { useEffect, useRef, useState } from "react";
import type { TChosenSetting, TPendingSetting, TSettingConfirm, TSettings, TSettingValue, TValueItem } from "@/types/settings";

export function useSettingConfirm(settings: TSettings, focusedItem: TValueItem | undefined): TSettingConfirm {
  const [chosen, setChosen] = useState<TChosenSetting | null>(null);
  const [pending, setPending] = useState<TPendingSetting | null>(null);
  const chosenRef = useRef(chosen);
  chosenRef.current = chosen;

  const focusedId = focusedItem?.id;
  const shownValues = chosen ? { ...settings.values, [chosen.item.id]: chosen.value } : settings.values;

  const choose = (item: TValueItem, value: TSettingValue): void => {
    const previous = settings.values[item.id];
    if (previous === undefined) return;

    setChosen(value === previous ? null : { item, value, previous });
  };

  const apply = (setting: TChosenSetting, onSettled?: () => void): void => {
    settings.set(setting.item.id, setting.value);
    setChosen(null);
    setPending({ item: setting.item, previous: setting.previous, onSettled });
  };

  const leave = (onLeave: () => void): void => {
    if (chosen) apply(chosen, onLeave);
    else onLeave();
  };

  const keep = (): void => {
    setPending(null);
    pending?.onSettled?.();
  };

  const revert = (): void => {
    if (pending) settings.set(pending.item.id, pending.previous);
    keep();
  };

  useEffect(() => {
    if (chosen && focusedId !== chosen.item.id) apply(chosen);
  }, [focusedId, chosen]);

  useEffect(
    () => () => {
      if (chosenRef.current) settings.set(chosenRef.current.item.id, chosenRef.current.value);
    },
    [],
  );

  return { pending, shownValues, choose, leave, keep, revert };
}
