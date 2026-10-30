import { createContext, useContext } from "react";
import type { TRouter } from "@/types/router";

export const RouterContext = createContext<TRouter | null>(null);

export function useRouter(): TRouter {
  const router = useContext(RouterContext);
  if (!router) throw new Error("useRouter: no RouterContext above this screen");

  return router;
}
