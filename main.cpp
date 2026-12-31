#include "VaultClient.h"
#include "database_config.h"

#include <cstdlib>
#include <iostream>
#include <pqxx/pqxx>

Vault::Client getVaultClient() {
  const char *roleId = std::getenv("APPROLE_ROLE_ID");
  const char *secretId = std::getenv("APPROLE_SECRET_ID");

  if (!roleId || !*roleId || !secretId || !*secretId) {
    throw ConfigurationError(
        "APPROLE_ROLE_ID and APPROLE_SECRET_ID must both be set");
  }

  // The Compose demonstration uses a development server on a private network.
  // A production deployment should use TLS and verify the server certificate.
  auto config = Vault::ConfigBuilder()
                    .withHost(Vault::Host{"vault"})
                    .withTlsEnabled(false)
                    .build();

  return Vault::Client{
      config,
      Vault::AppRoleStrategy{Vault::RoleId{roleId}, Vault::SecretId{secretId}}};
}

int connectWithCredentials(const Vault::Client &vaultClient,
                           const DatabaseConfig &databaseConfig) {
  try {
    Vault::Database database{vaultClient};
    const auto response =
        database.generateCredentials(Vault::Path{databaseConfig.secretRole});
    if (!response) {
      throw ConfigurationError(
          "Unable to generate database credentials from Vault");
    }
    const auto resolved = databaseConfig.withSecrets(*response);

    pqxx::connection connection{resolved.connectionString()};
    if (!connection.is_open()) {
      throw ConfigurationError("Could not connect to PostgreSQL");
    }

    pqxx::read_transaction transaction{connection};
    const auto rows = transaction.exec(
        "SELECT message FROM public.example_messages WHERE id = 1");
    if (rows.size() != 1) {
      throw ConfigurationError("Unable to read the sample database row");
    }
    transaction.commit();
    std::cout << "Connected\n";
    std::cout << "Read sample row: " << rows[0][0].as<std::string>() << '\n';
    std::cout << "Lease duration: " << resolved.leaseDuration << " seconds\n";
    return EXIT_SUCCESS;
  } catch (const ConfigurationError &error) {
    std::cerr << error.what() << '\n';
  } catch (const pqxx::failure &) {
    std::cerr << "Could not connect to PostgreSQL or read sample data\n";
  } catch (const std::exception &) {
    std::cerr << "Unexpected error while using database credentials\n";
  }
  return EXIT_FAILURE;
}

int main(int argc, char *argv[]) {
  if (argc > 2) {
    std::cerr << "Usage: main [config.json]\n";
    return EXIT_FAILURE;
  }

  try {
    const auto databaseConfig =
        getDatabaseConfiguration(argc == 2 ? argv[1] : "config.json");
    auto vaultClient = getVaultClient();
    if (!vaultClient.is_authenticated()) {
      throw ConfigurationError("Unable to authenticate to Vault");
    }

    const int result = connectWithCredentials(vaultClient, databaseConfig);

    // The database connection has closed. Revoking this service token also
    // revokes any dynamic credentials leased to it, even after a failed query.
    Vault::Tokens tokens{vaultClient};
    if (!tokens.revokeTokenSelf()) {
      throw ConfigurationError("Unable to revoke the Vault token; credentials "
                               "remain subject to lease expiry");
    }
    std::cout << "Revoked Vault token and its leases\n";
    return result;
  } catch (const ConfigurationError &error) {
    std::cerr << error.what() << '\n';
  } catch (const std::exception &) {
    std::cerr << "Unexpected error while obtaining or revoking credentials\n";
  }
  return EXIT_FAILURE;
}
