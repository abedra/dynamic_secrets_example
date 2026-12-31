#include "database_config.h"

#include <cstdlib>
#include <iostream>

void require(bool condition, const char *message) {
  if (!condition) {
    std::cerr << message << '\n';
    std::exit(EXIT_FAILURE);
  }
}

template <typename Function> void expectConfigurationError(Function function) {
  try {
    function();
  } catch (const ConfigurationError &) {
    return;
  }
  require(false, "Expected ConfigurationError");
}

int main() {
  const auto config =
      nlohmann::json::parse(
          R"({"port":5432,"host":"postgres","database":"vault","secret_role":"example"})")
          .get<DatabaseConfig>();
  require(config.secretRole == "example", "Expected configured Vault role");
  expectConfigurationError([&] { config.connectionString(); });
  const nlohmann::json response = {
      {"data", {{"username", "generated_user"}, {"password", "a b'\\c"}}},
      {"lease_id", "database/creds/example/test-lease"},
      {"lease_duration", 300},
      {"renewable", true}};
  auto resolved = config.withSecrets(response.dump());
  require(resolved.username == "generated_user", "Expected generated username");
  require(resolved.password == "a b'\\c", "Expected generated password");
  require(resolved.leaseId == "database/creds/example/test-lease" &&
              resolved.leaseDuration == 300 && resolved.renewable,
          "Expected lease metadata");
  require(config.username.empty() && config.leaseId.empty(),
          "The original configuration should be unchanged");
  require(resolved.connectionString() ==
              "host='postgres' port=5432 user='generated_user' password='a "
              "b\\'\\\\c' dbname='vault'",
          "Connection string must escape quotes and backslashes");
  resolved.password = std::string("a\0b", 3);
  expectConfigurationError([&] { resolved.connectionString(); });

  expectConfigurationError([&] { config.withSecrets("invalid JSON"); });
  expectConfigurationError([&] { config.withSecrets(R"({"data":null})"); });
  auto invalid = response;
  invalid["data"].erase("password");
  expectConfigurationError([&] { config.withSecrets(invalid.dump()); });
  invalid = response;
  invalid["data"]["username"] = "";
  expectConfigurationError([&] { config.withSecrets(invalid.dump()); });
  invalid = response;
  invalid["data"]["password"] = 123;
  expectConfigurationError([&] { config.withSecrets(invalid.dump()); });
  invalid = response;
  invalid["lease_id"] = "";
  expectConfigurationError([&] { config.withSecrets(invalid.dump()); });
  invalid = response;
  invalid["lease_duration"] = 0;
  expectConfigurationError([&] { config.withSecrets(invalid.dump()); });
  invalid["lease_duration"] = -1;
  expectConfigurationError([&] { config.withSecrets(invalid.dump()); });
  invalid["lease_duration"] = 0.5;
  expectConfigurationError([&] { config.withSecrets(invalid.dump()); });
  invalid = response;
  invalid["renewable"] = "true";
  expectConfigurationError([&] { config.withSecrets(invalid.dump()); });
  expectConfigurationError([&] {
    nlohmann::json::parse(R"({"port":5432.5})").get<DatabaseConfig>();
  });
  expectConfigurationError([&] {
    nlohmann::json::parse(R"({"port":4294967297})").get<DatabaseConfig>();
  });
  std::cout << "Configuration and lease checks passed\n";
}
