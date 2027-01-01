import { useEffect, useRef } from "react";

import { Box } from "@mui/material";

import Cursor from "./Cursor";

interface GameBoardProps {
  sendMessage: (message: string) => void;
  cursors: Map<string, { x: number; y: number }>;
  playerId: string;
}

const MOUSE_UPDATE_INTERVAL_MS = 1000 / 60;

const GameBoard = ({ sendMessage, cursors, playerId }: GameBoardProps) => {
  const gameBoardRef = useRef<HTMLDivElement>(null);
  const lastSentRef = useRef(0);

  useEffect(() => {
    const handleMouseMove = (event: MouseEvent) => {
      if (gameBoardRef.current) {
        const now = Date.now();
        if (now - lastSentRef.current >= MOUSE_UPDATE_INTERVAL_MS) {
          lastSentRef.current = now;
          const rect = gameBoardRef.current.getBoundingClientRect();
          const x = (event.clientX - rect.left) / rect.width;
          const y = (event.clientY - rect.top) / rect.height;
          sendMessage(
            JSON.stringify({
              type: "mouse_move",
              x,
              y,
            })
          );
        }
      }
    };

    const gameBoard = gameBoardRef.current;
    if (gameBoard) {
      gameBoard.addEventListener("mousemove", handleMouseMove);
    }

    return () => {
      if (gameBoard) {
        gameBoard.removeEventListener("mousemove", handleMouseMove);
      }
    };
  }, [sendMessage]);

  return (
    <Box
      ref={gameBoardRef}
      id="game-board"
      sx={{
        position: "absolute",
        top: 0,
        left: 0,
        width: "100%",
        height: "100%",
      }}
    >
      {Array.from(cursors.entries()).map(([id, pos]) => {
        const board = gameBoardRef.current;
        if (!board || id === playerId) return null;

        const rect = board.getBoundingClientRect();
        return (
          <Cursor
            key={id}
            left={pos.x * rect.width}
            top={pos.y * rect.height - 15}
          />
        );
      })}
    </Box>
  );
};

export default GameBoard;

// max size, transparent (lose the game board ref/ change it to use the parent class)
