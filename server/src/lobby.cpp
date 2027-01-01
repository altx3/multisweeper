#include "lobby.hpp"
#include "logger.hpp"

#include <utility>

Lobby::Lobby(lobby_id_t id, const player_id_t &host_id, std::string name,
             std::string visibility, std::string password,
             std::size_t max_players)
    : id_(std::move(id)), host_id_(host_id), name_(std::move(name)),
      visibility_(std::move(visibility)), password_(std::move(password)),
      max_players_(max_players)
{
  player_ids_.push_back(host_id);
}

auto Lobby::get_id() const -> const lobby_id_t &
{
  return id_;
}

auto Lobby::get_host_id() const -> const player_id_t &
{
  return host_id_;
}

auto Lobby::get_name() const -> const std::string &
{
  return name_;
}

auto Lobby::get_visibility() const -> const std::string &
{
  return visibility_;
}

auto Lobby::get_max_players() const -> std::size_t
{
  return max_players_;
}

auto Lobby::get_players() const -> const std::vector<player_id_t> &
{
  return player_ids_;
}

auto Lobby::is_player_in_lobby(const player_id_t &player_id) const -> bool
{
  return (std::find(player_ids_.begin(), player_ids_.end(), player_id) !=
          player_ids_.end());
}

auto Lobby::is_full() const -> bool
{
  return player_ids_.size() >= max_players_;
}

auto Lobby::has_password(const std::string &password) const -> bool
{
  return password_ == password;
}

void Lobby::add_player(const player_id_t &player_id)
{
  Logger::log("adding " + static_cast<std::string>(player_id));

  // Check if player_id already exists in player_ids_
  if (is_player_in_lobby(player_id))
  {
    Logger::warn("Player " + static_cast<std::string>(player_id) +
                 " already in lobby, skipping");
    return;
  }

  player_ids_.push_back(player_id);
}

void Lobby::remove_player(const player_id_t &player_id)
{
  player_ids_.erase(
    std::remove(player_ids_.begin(), player_ids_.end(), player_id),
    player_ids_.end());
}

auto Lobby::get_state() const -> json
{
  return {{"lobby_id", id_},
          {"host_id", host_id_},
          {"name", name_},
          {"visibility", visibility_},
          {"max_players", max_players_},
          {"player_count", player_ids_.size()},
          {"has_password", !password_.empty()},
          {"players", player_ids_}};
}
