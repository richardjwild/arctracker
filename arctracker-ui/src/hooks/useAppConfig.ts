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

import { useEffect, useState } from "react";
import { appConfig } from "../config/appConfig.ts";
import { messageFn } from "../language/messages.ts";
import { userMessages } from "../messages/userMessages.ts";

let configInitialisation: Promise<void> | undefined;

function initialiseAppConfig(): Promise<void> {
  if (!configInitialisation) {
    configInitialisation = appConfig
      .load()
      .then((config) => appConfig.apply(config))
      .catch((e) => {
        userMessages.logMessage({
          type: "warning",
          message: messageFn("failedToLoadConfig")(e as string),
        });
        return appConfig.setToDefault();
      });
  }
  return configInitialisation;
}

export default function useAppConfig() {
  const [ready, setReady] = useState(false);
  useEffect(() => {
    let cancelled = false;
    void initialiseAppConfig().then(() => {
      if (!cancelled) setReady(true);
    });
    return () => {
      cancelled = true;
    };
  }, []);
  return ready;
}
