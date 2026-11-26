import { confirmBackLegend } from "@/components/buttons/prompts";
import { PageLegend } from "@/components/page/PageLegend";

const fadeDelayMS = 900;

export function MenuLegend() {
  return <PageLegend entries={confirmBackLegend} delay={fadeDelayMS} />;
}
