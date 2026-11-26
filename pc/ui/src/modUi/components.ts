import { FrameButton } from "@/components/buttons/FrameButton";
import { GoldSlab } from "@/components/buttons/GoldSlab";
import { ensureModUiKit, type TModUiComponents } from "./theme";

export type { TModUiComponents };

export function bindModUiComponents(): TModUiComponents {
  const kit = ensureModUiKit();
  if (kit.components) return kit.components;

  const components: TModUiComponents = { FrameButton, GoldSlab };
  kit.components = components;
  return components;
}
