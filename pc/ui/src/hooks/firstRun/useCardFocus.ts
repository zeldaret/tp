import { useState } from "react";
import { useUiSound } from "@/hooks";

export function useCardFocus(cardCount: number) {
  const sound = useUiSound();
  const [focus, setFocus] = useState(0);
  const [lastCard, setLastCard] = useState(0);

  const focusOn = (index: number): void => {
    if (index === focus) return;

    sound.hover();
    setFocus(index);
    if (index < cardCount) setLastCard(index);
  };

  return { focus, lastCard, focusOn, setFocus };
}
