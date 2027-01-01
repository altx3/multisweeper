#include <nlohmann/json.hpp>

#include "logger.hpp"
#include "websocket_handler.hpp"

#include <cmath>

using json = nlohmann::json;

constexpr int POLICY_VIOLATION_CLOSE_CODE = 1008;
constexpr int UNSUPPORTED_DATA_CLOSE_CODE = 1003;

WebSocketHandler::WebSocketHandler(LobbyManager *lobby_manager, uWS::App *app)
    : lobby_manager_(lobby_manager), app_(app)
{
}

void WebSocketHandler::register_routes()
{
  app_->ws<WebSocketData>(
    "/*",
    {.open = [this](auto *ws) { on_open(ws); },
     .message = [this](auto *ws, std::string_view msg, uWS::OpCode op_code)
     { on_message(ws, msg, op_code); },
     .close = [this](auto *ws, int code, std::string_view reason)
     { on_close(ws, code, reason); }});
}

void WebSocketHandler::on_open(
  [[maybe_unused]] uWS::WebSocket<false, true, WebSocketData> *ws)
{
  Logger::log("WebSocket connection opened");
}

void WebSocketHandler::on_message(
  uWS::WebSocket<false, true, WebSocketData> *ws, std::string_view message,
  [[maybe_unused]] uWS::OpCode op_code)
{
  auto *ws_data = ws->getUserData();
  try
  {
    const json j = json::parse(message);
    const std::string type = j.at("type").get<std::string>();

    if (type == "init")
    {
      const lobby_id_t lobby_id(j.at("lobby_id").get<std::string>());
      const player_id_t player_id(j.at("player_id").get<std::string>());
      Lobby *lobby = lobby_manager_->get_lobby(lobby_id);

      if (lobby == nullptr || !lobby->is_player_in_lobby(player_id))
      {
        Logger::warn("Rejected WebSocket init for a missing lobby or player");
        ws->end(POLICY_VIOLATION_CLOSE_CODE, "Invalid lobby membership");
        return;
      }

      ws_data->lobby_id = lobby_id;
      ws_data->player_id = player_id;
      Logger::log(
        "Initialized ws_data - lobby_id: " + std::string(ws_data->lobby_id) +
        ", player_id: " + std::string(ws_data->player_id));
      connections_[ws_data->player_id] = ws;
    }
    else if (type == "mouse_move")
    {
      if (ws_data->lobby_id.empty() || ws_data->player_id.empty())
      {
        Logger::warn("Rejected mouse_move before WebSocket init");
        ws->end(POLICY_VIOLATION_CLOSE_CODE,
                "Initialize before sending mouse updates");
        return;
      }

      Lobby *lobby = lobby_manager_->get_lobby(ws_data->lobby_id);
      if (lobby == nullptr || !lobby->is_player_in_lobby(ws_data->player_id))
      {
        Logger::warn("Rejected mouse_move for an invalid lobby membership");
        ws->end(POLICY_VIOLATION_CLOSE_CODE, "Invalid lobby membership");
        return;
      }

      const double x = j.at("x").get<double>();
      const double y = j.at("y").get<double>();
      if (!std::isfinite(x) || !std::isfinite(y) || x < 0.0 || x > 1.0 ||
          y < 0.0 || y > 1.0)
      {
        Logger::warn("Rejected mouse_move with invalid coordinates");
        ws->end(UNSUPPORTED_DATA_CLOSE_CODE, "Invalid mouse coordinates");
        return;
      }

      const json message = {{"type", "mouse_update"},
                            {"player_id", std::string(ws_data->player_id)},
                            {"x", x},
                            {"y", y}};

      const std::string message_str = message.dump();

      for (const auto &[id, conn] : connections_)
      {
        if (id != ws_data->player_id && lobby->is_player_in_lobby(id))
        {
          conn->send(message_str, uWS::OpCode::TEXT);
        }
      }
    }
    else
    {
      Logger::warn("Unhandled message type: " + type);
    }
  }
  catch (const std::exception &e)
  {
    Logger::warn(std::string(message));
    Logger::warn("Error parsing message: " + std::string(e.what()));
  }
}

void WebSocketHandler::on_close(uWS::WebSocket<false, true, WebSocketData> *ws,
                                [[maybe_unused]] int code,
                                [[maybe_unused]] std::string_view reason)
{
  auto *ws_data = ws->getUserData();
  if (!ws_data->lobby_id.empty() && !ws_data->player_id.empty())
  {
    Logger::log("Player: " + std::string(ws_data->player_id) +
                " disconnected from Lobby: " + std::string(ws_data->lobby_id));
    lobby_manager_->leave_lobby(ws_data->lobby_id, ws_data->player_id);
    connections_.erase(ws_data->player_id);
  }
  else
  {
    Logger::log("Warning: Incomplete ws_data in on_close");
  }
}
