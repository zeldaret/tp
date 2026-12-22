import type { TGlyph, TPromptKey } from "@/types/input";
import { useInputMethod } from "@/hooks";
import { useSettingValues } from "@/hooks/settings/useSettingValues";
import { boundGlyph } from "./boundGlyph";
import { promptGlyph } from "./prompts";

export function usePromptGlyph(action: TPromptKey): TGlyph {
  const method = useInputMethod();
  const { values } = useSettingValues();

  return boundGlyph(method, action, values) ?? promptGlyph(method, action);
}
