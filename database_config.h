#pragma once

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string>

class ConfigurationError : public std::runtime_error {
public:
  using std::runtime_error::runtime_error;
};

struct DatabaseConfig {
  int port{};
  std::string host;
  std::string database;
  std::string secretRole;
  std::string username;
  std::string password;
  std::string leaseId;
  std::uint64_t leaseDuration{};
  bool renewable{};

  DatabaseConfig withSecrets(const std::string &response) const {
    try {
      const auto document = nlohmann::json::parse(response);
      const auto &credentials = document.at("data");
      const auto &duration = document.at("lease_duration");
      const auto &isRenewable = document.at("renewable");
      if (!duration.is_number_integer() || duration <= 0 ||
          !isRenewable.is_boolean()) {
        throw ConfigurationError("Invalid Vault database credentials response");
      }

      DatabaseConfig resolved = *this;
      resolved.username = credentials.at("username").get<std::string>();
      resolved.password = credentials.at("password").get<std::string>();
      resolved.leaseId = document.at("lease_id").get<std::string>();
      resolved.leaseDuration = duration.get<std::uint64_t>();
      resolved.renewable = isRenewable.get<bool>();
      if (resolved.username.empty() || resolved.password.empty() ||
          resolved.leaseId.empty()) {
        throw ConfigurationError("Invalid Vault database credentials response");
      }
      return resolved;
    } catch (const nlohmann::json::exception &) {
      throw ConfigurationError("Invalid Vault database credentials response");
    }
  }

  std::string connectionString() const {
    if (username.empty() || password.empty() || leaseId.empty() ||
        leaseDuration == 0) {
      throw ConfigurationError(
          "Database credentials have not been issued by Vault");
    }
    return "host=" + quote(host) + " port=" + std::to_string(port) +
           " user=" + quote(username) + " password=" + quote(password) +
           " dbname=" + quote(database);
  }

private:
  // libpq keyword/value connection strings use single quotes, with a backslash
  // before any literal quote or backslash within a value.
  static std::string quote(const std::string &value) {
    std::string quoted{"'"};
    for (char character : value) {
      if (character == '\0') {
        throw ConfigurationError("Invalid NUL byte in database configuration");
      }
      if (character == '\'' || character == '\\') {
        quoted += '\\';
      }
      quoted += character;
    }
    return quoted + "'";
  }
};

inline void from_json(const nlohmann::json &json, DatabaseConfig &config) {
  const auto &port = json.at("port");
  if (!port.is_number_integer() || port < 1 || port > 65535) {
    throw ConfigurationError("Invalid database port");
  }
  port.get_to(config.port);
  json.at("host").get_to(config.host);
  json.at("database").get_to(config.database);
  json.at("secret_role").get_to(config.secretRole);
}

inline DatabaseConfig
getDatabaseConfiguration(const std::filesystem::path &path) {
  std::ifstream input(path);
  if (!input) {
    throw ConfigurationError("Unable to open database configuration");
  }
  try {
    auto config =
        nlohmann::json::parse(input).at("database").get<DatabaseConfig>();
    if (config.host.empty() || config.database.empty() ||
        config.secretRole.empty()) {
      throw ConfigurationError("Invalid database configuration");
    }
    return config;
  } catch (const nlohmann::json::exception &) {
    throw ConfigurationError("Invalid database configuration");
  }
}
