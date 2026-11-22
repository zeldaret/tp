import { createContext, useContext } from "react";
import type { TMenuContext } from "@/types/mainMenu";

export const MenuContext = createContext<TMenuContext | null>(null);

export function useMenu(): TMenuContext {
  const menu = useContext(MenuContext);
  if (!menu) throw new Error("useMenu: no MenuContext above this part");

  return menu;
}
