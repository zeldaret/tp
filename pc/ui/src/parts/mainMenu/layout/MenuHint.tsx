import { useMenu } from "@/hooks/mainMenu/useMenu";
import { PageHint } from "@/components/page/PageHint";
import { MenuToggles } from "@/parts/mainMenu/buttons/MenuToggles";

const fadeDelayMS = 900;

export function MenuHint() {
  const { intro, entry } = useMenu();

  return <PageHint text={entry?.hint ?? ""} delay={intro ? fadeDelayMS : 0} aside={<MenuToggles />} />;
}
