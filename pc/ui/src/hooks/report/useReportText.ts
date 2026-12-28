import { useState } from "react";
import { setFocus } from "@getcreact/creact";
import { EInputMethod, EKeyLayer } from "@/types/input";
import { EReportField } from "@/types/report";
import type { TReportText, TReportTexts } from "@/types/report";
import { useInputMethod, useMenuKeys } from "@/hooks";

const emptyTexts: TReportTexts = {
  [EReportField.Title]: "",
  [EReportField.Description]: "",
  [EReportField.Contact]: "",
};

export function useReportText(): TReportText {
  const method = useInputMethod();
  const [texts, setTexts] = useState(emptyTexts);
  const [typing, setTyping] = useState<EReportField | null>(null);
  const [keyboard, setKeyboard] = useState<EReportField | null>(null);

  useMenuKeys(typing !== null, () => {}, EKeyLayer.Dialog);

  return {
    texts,
    typing,
    keyboard,
    change: (field, value) => setTexts((current) => ({ ...current, [field]: value })),
    write: (field) => {
      if (method === EInputMethod.Keyboard) setTyping(field);
      else setKeyboard(field);
    },
    focus: setTyping,
    blur: (field) => setTyping((current) => (current === field ? null : current)),
    stop: () => {
      setFocus(null);
      setTyping(null);
      setKeyboard(null);
    },
  };
}
