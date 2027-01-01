#include "http_handler.hpp"
#include "logger.hpp"
#include <nlohmann/json.hpp>

using json = nlohmann::json;

constexpr auto CLIENT_URL = "http://localhost:5173";
constexpr std::size_t MAX_REQUEST_BODY_SIZE = 1024ULL * 1024ULL;
constexpr std::size_t MIN_PLAYER_LIMIT = 2;
constexpr std::size_t MAX_PLAYER_LIMIT = 8;

HTTPHandler::HTTPHandler(LobbyManager *lobby_manager, uWS::App *app)
    : lobby_manager_(lobby_manager), app_(app)
{
}

void HTTPHandler::add_cors_headers(uWS::HttpResponse<false> *res)
{
  res->writeHeader("Access-Control-Allow-Origin", CLIENT_URL);
  res->writeHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
  res->writeHeader("Access-Control-Allow-Headers", "Content-Type");
}

void HTTPHandler::register_routes()
{
  // cors stuff

  app_->options("/user/create",
                [this](auto *res, [[maybe_unused]] auto *req)
                {
                  HTTPHandler::add_cors_headers(res);
                  res->end();
                });

  app_->options("/lobbies/create",
                [this](auto *res, [[maybe_unused]] auto *req)
                {
                  HTTPHandler::add_cors_headers(res);
                  res->end();
                });

  app_->options("/lobbies/:lobby_id/join",
                [this](auto *res, [[maybe_unused]] auto *req)
                {
                  HTTPHandler::add_cors_headers(res);
                  res->end();
                });

  app_->options("/lobbies/:lobby_id",
                [this](auto *res, [[maybe_unused]] auto *req)
                {
                  HTTPHandler::add_cors_headers(res);
                  res->end();
                });

  app_->options("/lobbies",
                [this](auto *res, [[maybe_unused]] auto *req)
                {
                  HTTPHandler::add_cors_headers(res);
                  res->end();
                });

  // create a user
  app_->post("/user/create", [this](auto *res, auto *req)
             { HTTPHandler::handle_create_user(res, req); });

  // create a lobby
  app_->post("/lobbies/create",
             [this](auto *res, auto *req) { handle_create_lobby(res, req); });

  // join a lobby from an id
  app_->post("/lobbies/:lobby_id/join",
             [this](auto *res, auto *req) { handle_join_lobby(res, req); });

  // check if a lobby exist if you directly enter the id
  app_->get("/lobbies/:lobby_id",
            [this](auto *res, auto *req) { handle_get_lobby(res, req); });

  // get a list of all lobbies
  app_->get("/lobbies",
            [this](auto *res, auto *req) { handle_get_lobbies(res, req); });
}

void HTTPHandler::handle_create_user(uWS::HttpResponse<false> *res,
                                     [[maybe_unused]] uWS::HttpRequest *req)
{
  auto player_id = generate_random_id<player_id_t>("player_");
  res->writeStatus("201 Created");
  HTTPHandler::add_cors_headers(res);
  res->end(json{{"player_id", player_id}}.dump());
}

void HTTPHandler::handle_create_lobby(uWS::HttpResponse<false> *res,
                                      [[maybe_unused]] uWS::HttpRequest *req)
{
  std::string body;
  const bool body_rejected = false;

  res->onData(
    [res, body = std::move(body), body_rejected = body_rejected,
     this](std::string_view chunk, bool isLast) mutable
    {
      if (body_rejected)
      {
        return;
      }

      if (chunk.size() > MAX_REQUEST_BODY_SIZE - body.size())
      {
        body_rejected = true;
        body.clear();
        res->writeStatus("413 Payload Too Large");
        HTTPHandler::add_cors_headers(res);
        res->end(json{{"error", "Request body too large"}}.dump());
        return;
      }

      body.append(chunk);

      if (isLast)
      {
        try
        {
          auto json_body = json::parse(body);
          const player_id_t host_id(json_body["host_id"].get<std::string>());
          const std::string name =
            json_body.value("name", "Untitled lobby").substr(0, 80);
          const std::string visibility =
            json_body.value("visibility", "public");
          const std::string password = visibility == "private"
                                         ? json_body.value("password", "")
                                         : std::string();
          const std::size_t max_players = json_body.value("max_players", 2);

          if (visibility != "public" && visibility != "private")
          {
            throw std::invalid_argument("Invalid lobby visibility");
          }
          if (visibility == "private" && password.empty())
          {
            throw std::invalid_argument("Private lobby requires a password");
          }
          if (max_players < MIN_PLAYER_LIMIT || max_players > MAX_PLAYER_LIMIT)
          {
            throw std::invalid_argument("Invalid player limit");
          }

          lobby_id_t lobby_id = lobby_manager_->create_lobby(
            host_id, name, visibility, password, max_players);

          res->writeStatus("201 Created");
          HTTPHandler::add_cors_headers(res);
          res->end(json{{"lobby_id", lobby_id}, {"host_id", host_id}}.dump());
        }
        catch (const std::exception &e)
        {
          // Handle invalid JSON or missing host_id
          Logger::warn("Error: " + static_cast<std::string>(e.what()));
          res->writeStatus("400 Bad Request");
          HTTPHandler::add_cors_headers(res);
          res->end(json{{"error", "Invalid request body"}}.dump());
        }
      }
    });

  res->onAborted([res]() { Logger::warn("No data sent, create lobby"); });
}

void HTTPHandler::handle_join_lobby(uWS::HttpResponse<false> *res,
                                    uWS::HttpRequest *req)
{
  std::string body;
  const bool body_rejected = false;
  const lobby_id_t lobby_id(std::string(req->getParameter("lobby_id")));

  res->onData(
    [res, lobby_id, body = std::move(body), body_rejected = body_rejected,
     this](std::string_view chunk, bool isLast) mutable
    {
      if (body_rejected)
      {
        return;
      }

      if (chunk.size() > MAX_REQUEST_BODY_SIZE - body.size())
      {
        body_rejected = true;
        body.clear();
        res->writeStatus("413 Payload Too Large");
        HTTPHandler::add_cors_headers(res);
        res->end(json{{"error", "Request body too large"}}.dump());
        return;
      }

      body.append(chunk);

      if (isLast)
      {
        try
        {
          auto json_body = json::parse(body);
          const player_id_t player_id(
            json_body["player_id"].get<std::string>());

          const std::string password = json_body.value("password", "");

          const LobbyManager::JoinResult result =
            lobby_manager_->join_lobby(lobby_id, player_id, password);
          if (result == LobbyManager::JoinResult::Joined)
          {
            res->writeStatus("200 OK");
            HTTPHandler::add_cors_headers(res);
            res->end(
              json{{"lobby_id", lobby_id}, {"player_id", player_id}}.dump());
          }
          else if (result == LobbyManager::JoinResult::Full)
          {
            res->writeStatus("409 Conflict");
            HTTPHandler::add_cors_headers(res);
            res->end(json{{"error", "Lobby is full"}}.dump());
          }
          else if (result == LobbyManager::JoinResult::InvalidPassword)
          {
            res->writeStatus("403 Forbidden");
            HTTPHandler::add_cors_headers(res);
            res->end(json{{"error", "Invalid lobby password"}}.dump());
          }
          else
          {
            res->writeStatus("404 Not Found");
            HTTPHandler::add_cors_headers(res);
            res->end(json{{"error", "Lobby not found"}}.dump());
          }
        }
        catch (const std::exception &e)
        {
          // Handle invalid JSON or missing player_id
          Logger::warn("Error: " + static_cast<std::string>(e.what()));
          res->writeStatus("400 Bad Request");
          HTTPHandler::add_cors_headers(res);
          res->end(json{{"error", "Invalid request body"}}.dump());
        }
      }
    });

  res->onAborted([res]() { Logger::warn("No data sent, join lobby"); });
}

void HTTPHandler::handle_get_lobby(uWS::HttpResponse<false> *res,
                                   uWS::HttpRequest *req)
{
  const lobby_id_t lobby_id(std::string(req->getParameter("lobby_id")));
  if (lobby_manager_->get_lobby(lobby_id) != nullptr)
  {
    res->writeStatus("200 OK");
    HTTPHandler::add_cors_headers(res);
    res->end(json{{"lobby_id", lobby_id}}.dump());
  }
  else
  {
    res->writeStatus("404 Not Found");
    HTTPHandler::add_cors_headers(res);
    res->end(json{{"error", "Lobby not found"}}.dump());
  }
}

void HTTPHandler::handle_get_lobbies(uWS::HttpResponse<false> *res,
                                     [[maybe_unused]] uWS::HttpRequest *req)
{
  const auto &lobbies = lobby_manager_->get_lobbies();
  nlohmann::json json_lobbies = nlohmann::json::array();
  for (const auto &[id, lobby] : lobbies)
  {
    json_lobbies.push_back(lobby.get_state());
  }

  const nlohmann::json response = {{"lobbies", json_lobbies}};

  res->writeStatus("200 OK");
  HTTPHandler::add_cors_headers(res);
  res->end(response.dump());
}
