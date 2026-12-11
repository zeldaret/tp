import { useEffect, useRef } from "react";
import { ERoute } from "@/types/router";
import type { TNavigation } from "@/types/router";
import { linkKey } from "@/utils/modBrowser/linkKey";
import { opensModLinks } from "@/utils/router/opensModLinks";
import { useModBrowserState } from "./useModBrowserState";

export function useModLinkRoute(navigation: TNavigation, route: ERoute): void {
  const key = linkKey(useModBrowserState()?.link);
  const followed = useRef("");

  useEffect(() => {
    if (!key) followed.current = "";
    if (!key || key === followed.current || !opensModLinks(route)) return;

    followed.current = key;
    navigation.replace(ERoute.ModBrowser);
  }, [key, route]);
}
