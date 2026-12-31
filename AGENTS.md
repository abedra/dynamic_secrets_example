# Dynamic credentials example agent guidelines

## Project context

- This C++17 demonstration accompanies the Dynamic Credentials blog post and
  follows the Transparent Secret Injection example. Keep the example small and
  preserve its educational focus.
- `main.cpp` authenticates via AppRole, obtains dynamic PostgreSQL credentials,
  reads a sample row, and revokes its own Vault token after the connection closes.
  `database_config.h` validates JSON, parses the credential lease response, and
  produces safely escaped connection strings.
- CMake links pinned libvault and libpqxx releases, and nlohmann/json. The
  Ubuntu 26.04 LTS Dockerfile runs CTest before producing a non-root image.
- `docker/docker-compose.yml`, `vault/setup`, and `Makefile` follow the secret
  injection example's workflow. Keep the Make targets, README, and runnable
  example consistent.

## Development guidelines

- Validate required database settings, generated username and password, and
  lease metadata. Missing or invalid Vault responses must terminate with a
  nonzero exit status before attempting a database connection.
- Preserve ownership of the AppRole strategy for the lifetime of the client.
  Use the documented database credentials endpoint and service-token revocation.
  Revoke the app's own token after its database connection closes, including on
  handled failures; keep bounded lease TTLs to cover abnormal termination.
- Keep the Vault policy scoped to reading `database/creds/example` and revoking
  the application's own token. Keep the PostgreSQL provisioning user separate
  from the generated login roles, and grant generated roles only the access
  needed for the example's read-only query.
- Escape every PostgreSQL connection string parameter and preserve special
  characters in secrets. Avoid logging real credentials, tokens, lease IDs, or
  generated `.env` files. The local Compose environment uses fixed demonstration
  credentials and a private network. Use disposable local services for tests.
- Follow existing C++ formatting. Update tests and README when behavior changes.
  Keep the blog snippets aligned with the repository when updating the article.
- Commit, push, or publish only when requested.

## Verification

Run `make test` before completing application, dependency, or environment
changes. It builds and exercises the example against an isolated Compose
project, including failure cases, distinct generated credentials, read-only
access, and lease revocation. The Docker build runs the C++ unit tests. For
local configuration tests use `cmake -S . -B build`, `cmake --build build
--parallel`, and `ctest --test-dir build --output-on-failure` with the required
development packages installed. Review `git diff --check` and report any
limitations.

Dependabot tracks GitHub Actions, Docker, and Compose image releases. Review
the pinned libvault and libpqxx releases and system-provided libraries separately
when updating dependencies. Keep the shared guidance here and tool-specific
instruction files focused on referencing it.
