import { useState } from "react";
import { EStartMode } from "@/types/bridge";
import type { TGameStart } from "@/types/bridge";
import { ENewGameStep } from "@/types/nameEntry";
import type { TNewGame } from "@/types/nameEntry";
import { useUiSound } from "@/hooks";
import { useStartGame } from "./useStartGame";

export function useNewGame(): TNewGame {
  const sound = useUiSound();
  const startGame = useStartGame();
  const [pending, setPending] = useState<TGameStart | null>(null);
  const [fileNamed, setFileNamed] = useState(false);

  const namesFile = pending?.mode === EStartMode.FreshFile;
  const openStep = namesFile && !fileNamed ? ENewGameStep.File : ENewGameStep.Names;

  return {
    step: pending ? openStep : null,
    fileName: pending?.fileName ?? null,
    begin: (start) => {
      sound.click();
      setFileNamed(false);
      setPending(start);
    },
    cancel: () => {
      if (namesFile && fileNamed) setFileNamed(false);
      else setPending(null);
    },
    nameFile: (fileName) => {
      if (!pending) return;

      setPending({ ...pending, fileName });
      setFileNamed(true);
    },
    confirm: (names) => {
      if (pending) startGame({ ...pending, ...names });
    },
  };
}
