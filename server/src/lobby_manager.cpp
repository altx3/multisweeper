#include "lobby_manager.hpp"
#include "logger.hpp"

auto LobbyManager::create_lobby(const player_id_t &host_id,
                                const std::string &name,
                                const std::string &visibility,
                                const std::string &password,
                                std::size_t max_players) -> lobby_id_t
{

  auto lobby_id = generate_random_id<lobby_id_t>("lobby_");
  lobbies_.emplace(lobby_id, Lobby(lobby_id, host_id, name, visibility,
                                   password, max_players));
  return lobby_id;
}

auto LobbyManager::get_lobby(const lobby_id_t &lobby_id) -> Lobby *
{
  auto it = lobbies_.find(lobby_id);
  if (it != lobbies_.end())
  {
    return &it->second;
  }
  return nullptr;
}

auto LobbyManager::get_lobbies() -> const std::map<lobby_id_t, Lobby> &
{
  return lobbies_;
}

auto LobbyManager::join_lobby(const lobby_id_t &lobby_id,
                              const player_id_t &player_id,
                              const std::string &password) -> JoinResult
{
  Lobby *lobby = get_lobby(lobby_id);
  if (lobby == nullptr)
  {
    return JoinResult::NotFound;
  }

  if (lobby->is_full() && !lobby->is_player_in_lobby(player_id))
  {
    return JoinResult::Full;
  }

  if (!lobby->has_password(password))
  {
    return JoinResult::InvalidPassword;
  }

  lobby->add_player(player_id);
  return JoinResult::Joined;
}

void LobbyManager::leave_lobby(const lobby_id_t &lobby_id,
                               const player_id_t &player_id)
{
  Lobby *lobby = get_lobby(lobby_id);
  if (lobby != nullptr)
  {
    lobby->remove_player(player_id);
    if (lobby->get_state()["players"].empty())
    {
      lobbies_.erase(lobby_id);
      Logger::log("deleting lobby: " + static_cast<std::string>(lobby_id));
    }
  }
}
