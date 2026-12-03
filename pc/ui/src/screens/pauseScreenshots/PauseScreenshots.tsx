import { ERoute } from "@/types/router";
import { OverlayLayout } from "@/layouts/overlay/OverlayLayout";
import { useRouter } from "@/router/routerContext";
import { ScreenshotGallery } from "@/parts/screenshots/ScreenshotGallery";

export function PauseScreenshots() {
  const router = useRouter();

  return (
    <OverlayLayout>
      <ScreenshotGallery onBack={() => router.replace(ERoute.Pause)} />
    </OverlayLayout>
  );
}
