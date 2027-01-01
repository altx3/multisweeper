import { useCallback, useEffect, useState } from "react";
import { useNavigate } from "react-router-dom";
import {
  Alert,
  Box,
  Button,
  ButtonBase,
  CircularProgress,
  Dialog,
  DialogActions,
  DialogContent,
  DialogTitle,
  MenuItem,
  Paper,
  Table,
  TableBody,
  TableCell,
  TableContainer,
  TableHead,
  TableRow,
  TextField,
  Typography,
} from "@mui/material";

import DefaultBox from "../components/common/DefaultBox";
import { useUser } from "../contexts/useUser";
import { GetLobbiesResponse, Lobby } from "../types/typings";

const API_URL = `${import.meta.env.VITE_SERVER_HTTP_URL}/lobbies`;
const POLL_INTERVAL_MS = 1000;

const panelSx = {
  width: "min(960px, calc(100vw - 32px))",
  bgcolor: "#252525",
  border: "1px solid #454545",
  borderRadius: 2,
  boxShadow: "0 24px 80px rgba(0, 0, 0, 0.55)",
  overflow: "hidden",
};

const tableSx = {
  tableLayout: "fixed",
  "& th": {
    bgcolor: "#303030",
    color: "#bdbdbd",
    fontSize: "0.75rem",
    fontWeight: 700,
    letterSpacing: "0.08em",
    textTransform: "uppercase",
  },
  "& td": {
    borderColor: "#3d3d3d",
    color: "#f5f5f5",
  },
  "& tbody tr:hover": {
    bgcolor: "#2d2d2d",
  },
};

const Lobbies = () => {
  const navigate = useNavigate();
  const { user, setUser } = useUser();
  const [lobbies, setLobbies] = useState<Lobby[]>([]);
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState<string | null>(null);
  const [createOpen, setCreateOpen] = useState(false);
  const [joinLobby, setJoinLobby] = useState<Lobby | null>(null);
  const [password, setPassword] = useState("");
  const [joinError, setJoinError] = useState<string | null>(null);
  const [joining, setJoining] = useState(false);
  const [name, setName] = useState("");
  const [visibility, setVisibility] = useState<"public" | "private">("public");
  const [maxPlayers, setMaxPlayers] = useState(2);

  const fetchLobbies = useCallback(async () => {
    try {
      const response = await fetch(API_URL);
      if (!response.ok) throw new Error("Failed to load lobbies");

      const data: GetLobbiesResponse & { lobbies: Lobby[] } =
        await response.json();
      setLobbies(data.lobbies);
      setError(null);
    } catch (err) {
      setError(err instanceof Error ? err.message : "Failed to load lobbies");
    } finally {
      setLoading(false);
    }
  }, []);

  useEffect(() => {
    void fetchLobbies();
    const interval = window.setInterval(
      () => void fetchLobbies(),
      POLL_INTERVAL_MS
    );
    return () => window.clearInterval(interval);
  }, [fetchLobbies]);

  const enterLobby = async (lobby: Lobby, lobbyPassword = "") => {
    const response = await fetch(`${API_URL}/${lobby.lobby_id}/join`, {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({
        player_id: user.player_id,
        password: lobbyPassword,
      }),
    });

    if (!response.ok) {
      const data = await response.json().catch(() => null);
      throw new Error(data?.error || "Failed to join lobby");
    }

    const updatedUser = { ...user, lobby_id: lobby.lobby_id };
    setUser(updatedUser);
    localStorage.setItem("user", JSON.stringify(updatedUser));
    navigate(`/lobby/${lobby.lobby_id}`);
  };

  const handleJoin = async (lobby: Lobby) => {
    try {
      setError(null);
      await enterLobby(lobby);
    } catch (err) {
      setError(err instanceof Error ? err.message : "Failed to join lobby");
    }
  };

  const handleCreate = async () => {
    try {
      setError(null);
      const response = await fetch(`${API_URL}/create`, {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({
          host_id: user.player_id,
          name: name.trim() || "Untitled lobby",
          visibility,
          password: visibility === "private" ? password : "",
          max_players: maxPlayers,
        }),
      });
      if (!response.ok) {
        const data = await response.json().catch(() => null);
        throw new Error(data?.error || "Failed to create lobby");
      }

      const lobby = await response.json();
      setCreateOpen(false);
      setName("");
      setPassword("");
      setVisibility("public");
      setMaxPlayers(2);
      await enterLobby(
        {
          lobby_id: lobby.lobby_id,
          host_id: lobby.host_id,
          name: name.trim() || "Untitled lobby",
          visibility,
          max_players: maxPlayers,
          player_count: 1,
          has_password: visibility === "private",
          players: [user.player_id],
        },
        visibility === "private" ? password : ""
      );
    } catch (err) {
      setError(err instanceof Error ? err.message : "Failed to create lobby");
    }
  };

  const handlePrivateJoin = async () => {
    if (!joinLobby || joining) return;
    try {
      setJoining(true);
      setJoinError(null);
      await enterLobby(joinLobby, password);
      setJoinLobby(null);
      setPassword("");
    } catch (err) {
      setJoinError(err instanceof Error ? err.message : "Failed to join lobby");
    } finally {
      setJoining(false);
    }
  };

  const closePasswordDialog = () => {
    if (joining) return;
    setJoinLobby(null);
    setPassword("");
    setJoinError(null);
  };

  const renderLobbyTable = (
    title: string,
    lobbyList: Lobby[],
    isPrivate: boolean
  ) => (
    <Box sx={{ mb: 3 }}>
      <Typography
        variant="subtitle1"
        sx={{ px: 2, py: 1.25, bgcolor: "#303030", fontWeight: 700 }}
      >
        {title} ({lobbyList.length})
      </Typography>
      {lobbyList.length === 0 ? (
        <Typography sx={{ px: 2, py: 2, color: "#9e9e9e" }}>
          No {title.toLowerCase()} lobbies available.
        </Typography>
      ) : (
        <TableContainer>
          <Table sx={tableSx} size="small">
            <TableHead>
              <TableRow>
                <TableCell sx={{ width: "45%" }}>Name</TableCell>
                <TableCell align="center" sx={{ width: "25%" }}>
                  Players
                </TableCell>
                <TableCell sx={{ width: "30%", pr: 2 }} />
              </TableRow>
            </TableHead>
            <TableBody>
              {lobbyList.map((lobby) => (
                <TableRow key={lobby.lobby_id}>
                  <TableCell>{lobby.name}</TableCell>
                  <TableCell align="center">
                    {lobby.player_count}/{lobby.max_players}
                  </TableCell>
                  <TableCell align="right" sx={{ pr: 2 }}>
                    <Box sx={{ display: "flex", justifyContent: "flex-end" }}>
                      <Button
                        size="small"
                        variant="outlined"
                        sx={{
                          color: "#d5a3e3",
                          borderColor: "#74467f",
                          "&:hover": {
                            bgcolor: "#35233b",
                            borderColor: "#a85ebd",
                          },
                        }}
                        disabled={lobby.player_count >= lobby.max_players}
                        onClick={() => {
                          if (isPrivate) {
                            setPassword("");
                            setJoinError(null);
                            setJoinLobby(lobby);
                          } else {
                            void handleJoin(lobby);
                          }
                        }}
                      >
                        {lobby.player_count >= lobby.max_players
                          ? "Full"
                          : "Join"}
                      </Button>
                    </Box>
                  </TableCell>
                </TableRow>
              ))}
            </TableBody>
          </Table>
        </TableContainer>
      )}
    </Box>
  );

  const publicLobbies = lobbies.filter(
    (lobby) => lobby.visibility === "public"
  );
  const privateLobbies = lobbies.filter(
    (lobby) => lobby.visibility === "private"
  );

  return (
    <DefaultBox sx={{ px: 2, py: 4 }}>
      <ButtonBase
        onClick={() => navigate("/")}
        sx={{ borderRadius: 1, mb: 3, p: 0 }}
      >
        <Typography variant="h2" color="primary">
          Multisweeper++ 💣
        </Typography>
      </ButtonBase>

      <Paper sx={panelSx}>
        <Box
          sx={{
            display: "flex",
            alignItems: "center",
            justifyContent: "space-between",
            gap: 2,
            px: 3,
            py: 2.5,
            borderBottom: "1px solid #454545",
          }}
        >
          <Typography variant="h4" sx={{ color: "#e5d0ea" }}>
            Lobbies
          </Typography>
          <Button
            variant="contained"
            sx={{
              bgcolor: "#692a7a",
              "&:hover": { bgcolor: "#7d368f" },
            }}
            onClick={() => setCreateOpen(true)}
          >
            Create lobby
          </Button>
        </Box>

        <Box sx={{ p: 2 }}>
          {error && (
            <Alert severity="error" sx={{ mb: 2 }}>
              {error}
            </Alert>
          )}
          {loading && lobbies.length === 0 ? (
            <Typography sx={{ px: 2, py: 4, textAlign: "center" }}>
              Loading lobbies...
            </Typography>
          ) : (
            <>
              {renderLobbyTable("Public", publicLobbies, false)}
              {renderLobbyTable("Private", privateLobbies, true)}
            </>
          )}
        </Box>
      </Paper>

      <Dialog
        open={createOpen}
        onClose={() => setCreateOpen(false)}
        fullWidth
        maxWidth="sm"
        PaperProps={{
          sx: {
            bgcolor: "#252525",
            color: "#f5f5f5",
            border: "1px solid #454545",
            boxShadow: "0 24px 80px rgba(0, 0, 0, 0.7)",
          },
        }}
      >
        <DialogTitle
          sx={{ borderBottom: "1px solid #454545", bgcolor: "#303030" }}
        >
          Create lobby
        </DialogTitle>
        <DialogContent
          sx={{
            display: "grid",
            gap: 2,
            pt: 2,
            "& .MuiFilledInput-root": { bgcolor: "#303030", color: "#fff" },
            "& .MuiFilledInput-root:hover": { bgcolor: "#353535" },
            "& .MuiFilledInput-root.Mui-focused": { bgcolor: "#353535" },
            "& .MuiInputLabel-root": { color: "#bdbdbd" },
            "& .MuiInputBase-input": { color: "#fff" },
            "& .MuiFilledInput-underline:before": { borderBottomColor: "#555" },
            "& .MuiFilledInput-underline:after": {
              borderBottomColor: "#a85ebd",
            },
          }}
        >
          <TextField
            autoFocus
            variant="filled"
            label="Lobby name"
            value={name}
            onChange={(event) => setName(event.target.value)}
            inputProps={{ maxLength: 80 }}
          />
          <TextField
            select
            variant="filled"
            label="Visibility"
            value={visibility}
            SelectProps={{
              MenuProps: {
                PaperProps: {
                  sx: {
                    bgcolor: "#303030",
                    color: "#f5f5f5",
                    border: "1px solid #555",
                  },
                },
                MenuListProps: {
                  sx: {
                    "& .MuiMenuItem-root": {
                      color: "#f5f5f5",
                    },
                    "& .MuiMenuItem-root:hover": {
                      bgcolor: "#454545",
                    },
                    "& .MuiMenuItem-root.Mui-selected": {
                      bgcolor: "#692a7a",
                      color: "#fff",
                    },
                    "& .MuiMenuItem-root.Mui-selected:hover": {
                      bgcolor: "#7d368f",
                    },
                  },
                },
              },
            }}
            onChange={(event) =>
              setVisibility(event.target.value as "public" | "private")
            }
          >
            <MenuItem value="public">Public</MenuItem>
            <MenuItem value="private">Private</MenuItem>
          </TextField>
          <TextField
            variant="filled"
            label="Player limit"
            type="number"
            value={maxPlayers}
            onChange={(event) =>
              setMaxPlayers(
                Math.min(8, Math.max(2, Number(event.target.value) || 2))
              )
            }
            inputProps={{ min: 2, max: 8 }}
          />
          {visibility === "private" && (
            <TextField
              variant="filled"
              label="Password"
              type="password"
              value={password}
              onChange={(event) => setPassword(event.target.value)}
              required
            />
          )}
        </DialogContent>
        <DialogActions sx={{ px: 3, pb: 3, gap: 1 }}>
          <Button
            onClick={() => setCreateOpen(false)}
            sx={{ color: "#bdbdbd" }}
          >
            Cancel
          </Button>
          <Button
            variant="contained"
            sx={{
              bgcolor: "#692a7a",
              "&:hover": { bgcolor: "#7d368f" },
            }}
            disabled={visibility === "private" && password.trim().length === 0}
            onClick={() => void handleCreate()}
          >
            Create
          </Button>
        </DialogActions>
      </Dialog>

      <Dialog
        open={joinLobby !== null}
        onClose={closePasswordDialog}
        fullWidth
        maxWidth="xs"
        PaperProps={{
          sx: {
            bgcolor: "#252525",
            color: "#f5f5f5",
            border: "1px solid #454545",
            borderRadius: 2,
            boxShadow: "0 24px 80px rgba(0, 0, 0, 0.7)",
          },
        }}
      >
        <DialogTitle
          sx={{
            borderBottom: "1px solid #454545",
            bgcolor: "#303030",
            fontWeight: 700,
          }}
        >
          Enter lobby password
        </DialogTitle>
        <DialogContent
          sx={{
            display: "grid",
            gap: 2,
            pt: 3,
            "& .MuiFilledInput-root": { bgcolor: "#303030", color: "#fff" },
            "& .MuiFilledInput-root:hover": { bgcolor: "#353535" },
            "& .MuiFilledInput-root.Mui-focused": { bgcolor: "#353535" },
            "& .MuiInputLabel-root": { color: "#bdbdbd" },
            "& .MuiInputBase-input": { color: "#fff" },
            "& .MuiFilledInput-underline:before": { borderBottomColor: "#555" },
            "& .MuiFilledInput-underline:after": {
              borderBottomColor: "#a85ebd",
            },
          }}
        >
          {joinError && (
            <Alert
              severity="error"
              sx={{ bgcolor: "#4a2424", color: "#ffcaca" }}
            >
              {joinError}
            </Alert>
          )}
          <TextField
            autoFocus
            variant="filled"
            label="Password"
            type="password"
            value={password}
            onChange={(event) => setPassword(event.target.value)}
            onKeyDown={(event) => {
              if (event.key === "Enter" && password.trim().length > 0) {
                event.preventDefault();
                void handlePrivateJoin();
              }
            }}
            error={joinError !== null}
            helperText={joinError ? "Check the password and try again." : " "}
            disabled={joining}
            fullWidth
          />
        </DialogContent>
        <DialogActions
          sx={{
            px: 3,
            pb: 3,
            gap: 1,
            borderTop: "1px solid #454545",
            pt: 2,
          }}
        >
          <Button
            onClick={closePasswordDialog}
            sx={{ color: "#bdbdbd" }}
            disabled={joining}
          >
            Cancel
          </Button>
          <Button
            variant="contained"
            sx={{
              bgcolor: "#692a7a",
              "&:hover": { bgcolor: "#7d368f" },
            }}
            disabled={password.trim().length === 0 || joining}
            onClick={() => void handlePrivateJoin()}
            startIcon={
              joining ? (
                <CircularProgress size={16} sx={{ color: "#fff" }} />
              ) : undefined
            }
          >
            {joining ? "Joining..." : "Join lobby"}
          </Button>
        </DialogActions>
      </Dialog>
    </DefaultBox>
  );
};

export default Lobbies;
