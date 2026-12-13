import { useState } from "react";
import type { TGameStart } from "@/types/bridge";
import type { TNewGame } from "@/types/nameEntry";
import { useUiSound } from "@/hooks";
import { useStartGame } from "./useStartGame";

export function useNewGame(): TNewGame {
  const sound = useUiSound();
  const startGame = useStartGame();
  const [pending, setPending] = useState<TGameStart | null>(null);

  return {
    naming: pending !== null,
    begin: (start) => {
      sound.click();
      setPending(start);
    },
    cancel: () => setPending(null),
    confirm: (names) => {
      if (pending) startGame({ ...pending, ...names });
    },
  };
}
