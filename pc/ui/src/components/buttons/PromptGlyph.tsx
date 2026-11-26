import type { TPromptKey } from "@/types/input";
import { useInputMethod } from "@/hooks";
import { ButtonGlyph } from "./ButtonGlyph";
import { promptGlyph } from "./prompts";

export interface IPromptGlyphProps {
  action: TPromptKey;
  size: number;
}

export function PromptGlyph({ action, size }: IPromptGlyphProps) {
  const glyph = promptGlyph(useInputMethod(), action);

  return <ButtonGlyph kind={glyph.kind} text={glyph.text} size={size} />;
}
