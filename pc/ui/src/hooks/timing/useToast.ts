import { useEffect, useState } from "react";
import { EToastTone } from "@/types/toast";
import type { TShowToast, TToast } from "@/types/toast";

const visibleMS = 2400;

export function useToast(): [TToast, TShowToast] {
  const [toast, setToast] = useState<TToast>({ message: null, tone: EToastTone.Info, nonce: 0 });

  useEffect(() => {
    if (!toast.message) return;

    const hide = setTimeout(() => setToast((current) => ({ ...current, message: null })), visibleMS);

    return () => clearTimeout(hide);
  }, [toast.nonce, toast.message]);

  const show: TShowToast = (message, tone = EToastTone.Info) => {
    setToast((current) => ({ message, tone, nonce: current.nonce + 1 }));
  };

  return [toast, show];
}
