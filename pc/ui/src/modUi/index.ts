import "./kit.css";
import { bindModUiComponents } from "./components";
import { ensureModUiKit } from "./theme";

export { ensureModUiKit, setModUiLayout, modUiClass, modUiColors, modUiFonts, modUiStyles } from "./theme";
export { bindModUiComponents } from "./components";
export type { TModUiKit, TModUiLayout, TModUiComponents } from "./theme";

ensureModUiKit();
bindModUiComponents();
