import type { TPromptKey } from "@/types/input";
import { ButtonGlyph } from "./ButtonGlyph";
import { usePromptGlyph } from "./usePromptGlyph";

export interface IPromptGlyphProps {
  action: TPromptKey;
  size: number;
}

export function PromptGlyph({ action, size }: IPromptGlyphProps) {
  const glyph = usePromptGlyph(action);

  return <ButtonGlyph kind={glyph.kind} text={glyph.text} size={size} />;
}
