import { confirmBackLegend } from "@/components/buttons/prompts";
import { PageLegend } from "@/components/page/PageLegend";
import { useMenu } from "@/hooks/mainMenu/useMenu";

const fadeDelayMS = 900;

export function MenuLegend() {
  const { intro } = useMenu();

  return <PageLegend entries={confirmBackLegend} delay={intro ? fadeDelayMS : 0} />;
}
