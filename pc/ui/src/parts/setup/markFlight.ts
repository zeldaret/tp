import type { TBox } from "@/types/layout";
import type { TMarkFrame } from "@/types/setup";
import { mix } from "@/utils/math/mix";
import { mixBox } from "@/utils/math/mixBox";
import { phase } from "@/utils/math/phase";
import { smoothStep } from "@/utils/math/smoothStep";

const moveStart = 0.18;
const restOpacity = 0.8;

export function markFrame(rest: TBox, landed: TBox, progress: number): TMarkFrame {
  const move = smoothStep(phase(progress, moveStart, 1));

  return {
    box: mixBox(rest, landed, move),
    opacity: mix(restOpacity, 1, move),
    glow: move,
  };
}
