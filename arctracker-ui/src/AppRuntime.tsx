/*
 * This file is part of Arctracker.
 *
 * Arctracker is free software: you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version.
 *
 * Arctracker is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along with
 * Arctracker. If not, see https://www.gnu.org/licenses/.
 */

import React from "react";
import useInitialModule from "./hooks/useInitialModule.ts";
import usePolling from "./hooks/usePolling.ts";
import useMidiPlayback from "./hooks/useMidiPlayback.ts";
import useExportMonitoring from "./hooks/useExportMonitoring.ts";
import useKeyboardInput from "./hooks/useKeyboardInput.ts";
import useAnimation from "./hooks/useAnimation.ts";
import { useExitGuard } from "./hooks/useExitGuard.ts";
import { useMainMenu } from "./hooks/useMainMenu.ts";
import useAppConfig from "./hooks/useAppConfig.ts";
import useWelcomeMessage from "./hooks/useWelcomeMessage.ts";
import { useOpenFileListener } from "./hooks/useOpenFileListener.ts";
import { useWindowCloseHandler } from "./hooks/useWindowCloseHandler.ts";

interface AppRuntimeProps {
  children: React.ReactNode;
}

export default function AppRuntime({ children }: AppRuntimeProps) {
  useMainMenu();
  useWindowCloseHandler();
  useExitGuard();
  useInitialModule();
  usePolling();
  useMidiPlayback();
  useExportMonitoring();
  useKeyboardInput();
  useAnimation();
  const appConfigReady = useAppConfig();
  useOpenFileListener(appConfigReady);
  useWelcomeMessage();
  return <>{children}</>;
}
