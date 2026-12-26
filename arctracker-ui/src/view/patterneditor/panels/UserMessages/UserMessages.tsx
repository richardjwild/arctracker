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

import "./UserMessages.css";
import { useStore } from "../../../../store/useStore.ts";
import { UserMessage } from "../../../../messages/userMessages.ts";

interface MessageProps {
  message?: UserMessage;
}

function Message({ message }: MessageProps) {
  return (
    <div className="message">
      {message && (
        <>
          {getIcon(message)} {message.message}
        </>
      )}
    </div>
  );
}

function getIcon(message: UserMessage): string {
  switch (message.type) {
    case "welcome":
      return "👋";
    case "info":
      return "ℹ️";
    case "warning":
      return "⚠️";
  }
}

export default function UserMessages() {
  const messages = useStore((state) => state.userMessages);
  const recentMessages = messages.slice(-2);
  const secondLatest = recentMessages.length === 2 ? recentMessages[0] : undefined;
  const latest = recentMessages[recentMessages.length - 1];

  return (
    <div className="userMessages">
      <div className="messages">
        <Message message={secondLatest} />
        <Message message={latest} />
      </div>
    </div>
  );
}
