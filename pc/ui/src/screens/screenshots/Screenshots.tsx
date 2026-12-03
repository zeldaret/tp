import { ERoute } from "@/types/router";
import { useMenuMusic } from "@/hooks/mainMenu";
import { MenuLayout } from "@/layouts/menu/MenuLayout";
import { useRouter } from "@/router/routerContext";
import { ScreenshotGallery } from "@/parts/screenshots/ScreenshotGallery";

export function Screenshots() {
  const router = useRouter();

  useMenuMusic(false);

  return (
    <MenuLayout intro={false}>
      <ScreenshotGallery onBack={() => router.replace(ERoute.MainMenu)} />
    </MenuLayout>
  );
}
