# Secrets Management: Dynamic Credentials

A C++17 example of obtaining leased PostgreSQL credentials from HashiCorp Vault
using [libvault](https://github.com/abedra/libvault). It accompanies the
[Dynamic Credentials article](https://aaronbedra.com/post/dynamic_secrets/) and
follows the [Transparent Secret Injection example](https://github.com/abedra/secrets_injection_example).

## Run the example

Install Docker with Docker Compose and GNU Make. From the repository root:

```sh
make demo
```

This starts a development Vault and PostgreSQL, waits for both to be healthy,
configures AppRole and Vault's database secrets engine, builds the application,
and runs it. The application connects using newly generated database credentials,
reads a sample row, reports the lease duration, closes the database connection,
and revokes its Vault token and associated leases. The output includes:

```text
Connected
Read sample row: Hello from PostgreSQL
```

The application image uses Ubuntu 26.04 LTS, libvault 1.0.0, libpqxx 7.10.7, and
nlohmann/json. CMake downloads the pinned releases of libvault and libpqxx.
The latter includes fixes for a [shutdown crash on Ubuntu 26.04](https://github.com/jtv/libpqxx/issues/1195).
Ubuntu provides libcurl, libpq, and nlohmann/json. The build runs configuration
and lease parsing unit tests. The application runs as a non-root user.

You can run the individual steps:

```sh
make up           # Start Vault and PostgreSQL
make vault-setup  # Configure the database engine and AppRole
make run         # Build and run the application
make down        # Stop and remove the Compose containers
```

`make vault` starts just Vault. `make postgres` starts just PostgreSQL. The
services communicate on their private Compose network, so they need no host
ports. Run `make setup` after restarting the development Vault or when AppRole
credentials expire to provision fresh credentials. PostgreSQL uses a named
volume; `docker compose -f docker/docker-compose.yml down -v` removes it.

## How dynamic credentials work

The configuration file identifies the database and Vault database role. It
contains no database username or password.

```json
{
  "database": {
    "host": "postgres",
    "port": 5432,
    "database": "vault",
    "secret_role": "example"
  }
}
```

`vault/setup` uses the CLI in the running Vault container to set up AppRole
and the PostgreSQL database secrets engine. It obtains a Role ID and Secret ID
and saves them to a privately permissioned `.env` file ignored by Git.
The application logs in with AppRole and reads `database/creds/example`.
Its policy grants read access only to that credential endpoint and update
access to `auth/token/revoke-self` for revoking its own service token.

PostgreSQL's `vault_provisioner` account has `CREATEROLE` and the ability to
assign membership in `example_reader`. The database engine uses it to create,
renew, and drop generated login roles. Each generated role inherits access to
connect and read the sample table, and receives a password expiration time.
The application never requires the provisioning account's credentials.

The response includes the username and password, a lease ID, a lease duration,
and a renewability flag. The default lease lasts five minutes and can be
renewed up to fifteen minutes, subject to the issuing token's lifetime. The
application connects only when all required credential and lease fields are
valid. It escapes connection-string values and avoids printing passwords, token
values, or lease IDs. Authentication, credential issuance, query, and token
revocation failures return a nonzero exit status.

## Lease lifecycle

The application is a short-lived demonstration. It closes the database
connection and revokes its own service token, including after handled database
failures. Vault revokes leases associated with the token. If the application is
interrupted or revocation fails, the credentials remain subject to their
bounded lease lifetime. A long-running consumer must renew a valid lease or
request replacement credentials, transition its connections, and handle expiry
and revocation. PostgreSQL password expiration limits new password-based logins;
connection pools and existing sessions require their own lifecycle management.
See the [Vault lease documentation](https://developer.hashicorp.com/vault/docs/concepts/lease)
and [PostgreSQL database secrets engine documentation](https://developer.hashicorp.com/vault/docs/secrets/databases/postgresql).

This is a disposable local demonstration with a development-mode Vault,
plaintext networking inside Compose, and fixed demonstration bootstrap
credentials. A production environment requires verified TLS, securely
provisioned AppRole and database provisioning credentials, and appropriate
access policies and credential lifecycle management.

## Development and tests

CMake defines the C++ build and pins the upstream dependencies. The Makefile
provides convenience targets for CMake and Docker Compose. Both examples use
the same build and development workflow.

Run `make test` with Docker Compose, Make, and jq installed. It builds and runs
configuration unit tests, authenticates against an isolated Vault, tests the
application's read-only query and error paths, generates distinct database
identities, checks their actual PostgreSQL permissions, and exercises renewal,
individual lease revocation, and service-token revocation. Test containers,
volumes, image tags, and temporary credentials are cleaned up afterward.

For a local build, install CMake 3.24 or later, a C++17 compiler, pkg-config,
libcurl and PostgreSQL (libpq) development headers, and nlohmann/json. Run:

```sh
cmake -S . -B build
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The executable is `build/main`. Run the Compose example for network access to
the development Vault and PostgreSQL service names.
