import type { TSettings } from "@/types/settings";

const CATEGORY = "Freecam";

export function freecamSettings(settings: TSettings): TSettings {
  return { ...settings, schema: settings.schema?.filter((category) => category.label === CATEGORY) ?? null };
}

export function withoutFreecam(settings: TSettings): TSettings {
  return { ...settings, schema: settings.schema?.filter((category) => category.label !== CATEGORY) ?? null };
}
