import { EMenuItem } from "@/types/mainMenu";
import type { TMenuEntry } from "@/types/mainMenu";

export function mainItems(hasSave: boolean): TMenuEntry[] {
  const start: TMenuEntry[] = hasSave
    ? [
        { key: EMenuItem.Continue, label: "Continue", hint: "Resume your most recent save" },
        { key: EMenuItem.Load, label: "Load Game", hint: "Pick a hero and load an existing save" },
      ]
    : [{ key: EMenuItem.New, label: "New Game", hint: "Choose a slot and begin a fresh save" }];

  return [
    ...start,
    { key: EMenuItem.Mods, label: "Mods", hint: "Manage mods" },
    { key: EMenuItem.TexturePacks, label: "Texture Packs", hint: "Manage texture packs" },
    { key: EMenuItem.Settings, label: "Settings", hint: "Display, audio, controls" },
    { key: EMenuItem.More, label: "More", hint: "Show additional options" },
  ];
}
