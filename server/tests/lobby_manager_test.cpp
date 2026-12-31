#include "lobby_manager.hpp"

#include <cassert>

auto main() -> int
{
  LobbyManager manager;
  const player_id_t host("player_host");
  const player_id_t guest("player_guest");

  const lobby_id_t lobby_id = manager.create_lobby(host);
  Lobby *lobby = manager.get_lobby(lobby_id);
  assert(lobby != nullptr);
  assert(lobby->get_host_id() == host);
  assert(lobby->is_player_in_lobby(host));

  assert(manager.join_lobby(lobby_id, guest));
  assert(lobby->is_player_in_lobby(guest));

  manager.leave_lobby(lobby_id, host);
  assert(lobby->is_player_in_lobby(host) == false);
  assert(manager.get_lobby(lobby_id) != nullptr);

  manager.leave_lobby(lobby_id, guest);
  assert(manager.get_lobby(lobby_id) == nullptr);
  assert(manager.join_lobby(lobby_id, guest) == false);
}
