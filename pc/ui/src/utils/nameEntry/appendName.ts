import type { TNameRule } from "@/types/nameEntry";

export function appendName(name: string, text: string, rule: TNameRule): string {
  const typed = [...text].filter((character) => rule.characters.test(character)).join("");

  return (name + typed).slice(0, rule.maxLength);
}
