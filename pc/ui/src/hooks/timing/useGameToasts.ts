import { useRef, useState } from "react";
import type { TGameToast, TGameToastContent } from "@/types/toast";

const toastVisibleMS = 3200;
const maxToasts = 3;

export function useGameToasts(): [TGameToast[], (content: TGameToastContent) => void] {
  const [toasts, setToasts] = useState<TGameToast[]>([]);
  const nextId = useRef(0);

  const show = (content: TGameToastContent): void => {
    const id = ++nextId.current;
    setToasts((current) => [...current, { ...content, id }].slice(-maxToasts));
    setTimeout(() => setToasts((current) => current.filter((toast) => toast.id !== id)), toastVisibleMS);
  };

  return [toasts, show];
}
