import { nameCharacters, nameMaxLength } from "@/parts/nameEntry/nameRules";

export function appendName(name: string, text: string): string {
  const typed = [...text].filter((character) => nameCharacters.test(character)).join("");

  return (name + typed).slice(0, nameMaxLength);
}
