import { useMenu } from "@/hooks/mainMenu/useMenu";
import { PageHint } from "@/components/page/PageHint";
import { MenuToggles } from "@/parts/mainMenu/buttons/MenuToggles";

const fadeDelayMS = 900;

export function MenuHint() {
  const { entry } = useMenu();

  return <PageHint text={entry?.hint ?? ""} delay={fadeDelayMS} aside={<MenuToggles />} />;
}
