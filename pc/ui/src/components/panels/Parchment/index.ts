import { Parchment as ParchmentPanel } from "./Parchment";
import { ParchmentDivider } from "./ParchmentDivider";
import { ParchmentFooter } from "./ParchmentFooter";
import { ParchmentHint } from "./ParchmentHint";
import { ParchmentRow } from "./ParchmentRow";
import { ParchmentText } from "./ParchmentText";

export const Parchment = Object.assign(ParchmentPanel, {
  Text: ParchmentText,
  Row: ParchmentRow,
  Hint: ParchmentHint,
  Divider: ParchmentDivider,
  Footer: ParchmentFooter,
});
