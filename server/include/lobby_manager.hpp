#pragma once

#include <cstdint>
#include <map>
#include <string>

#include "lobby.hpp"
class LobbyManager
{
public:
  enum class JoinResult : std::uint8_t
  {
    Joined,
    NotFound,
    Full,
    InvalidPassword,
  };

  auto create_lobby(const player_id_t &host_id, const std::string &name,
                    const std::string &visibility, const std::string &password,
                    std::size_t max_players) -> lobby_id_t;
  auto get_lobby(const lobby_id_t &lobby_id) -> Lobby *;
  auto get_lobbies() -> const std::map<lobby_id_t, Lobby> &;
  auto join_lobby(const lobby_id_t &lobby_id, const player_id_t &player_id,
                  const std::string &password = "") -> JoinResult;
  void leave_lobby(const lobby_id_t &lobby_id, const player_id_t &player_id);

private:
  std::map<lobby_id_t, Lobby> lobbies_;
};
