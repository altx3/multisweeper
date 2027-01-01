#include "lobby_manager.hpp"

#include <cassert>

auto main() -> int
{
  LobbyManager manager;
  const player_id_t host("player_host");
  const player_id_t guest("player_guest");
  const player_id_t third("player_third");

  const lobby_id_t lobby_id =
    manager.create_lobby(host, "Test lobby", "private", "secret", 2);
  Lobby *lobby = manager.get_lobby(lobby_id);
  assert(lobby != nullptr);
  assert(lobby->get_host_id() == host);
  assert(lobby->is_player_in_lobby(host));
  assert(lobby->get_name() == "Test lobby");
  assert(lobby->get_visibility() == "private");
  assert(lobby->get_max_players() == 2);

  assert(manager.join_lobby(lobby_id, guest, "wrong") ==
         LobbyManager::JoinResult::InvalidPassword);
  assert(manager.join_lobby(lobby_id, guest, "secret") ==
         LobbyManager::JoinResult::Joined);
  assert(lobby->is_player_in_lobby(guest));
  assert(lobby->is_full());
  assert(manager.join_lobby(lobby_id, third, "secret") ==
         LobbyManager::JoinResult::Full);

  manager.leave_lobby(lobby_id, host);
  assert(lobby->is_player_in_lobby(host) == false);
  assert(manager.get_lobby(lobby_id) != nullptr);

  manager.leave_lobby(lobby_id, guest);
  assert(manager.get_lobby(lobby_id) == nullptr);
  assert(manager.join_lobby(lobby_id, guest, "secret") ==
         LobbyManager::JoinResult::NotFound);
}
