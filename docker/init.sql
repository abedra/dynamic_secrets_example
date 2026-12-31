-- A disposable database with a table and a read-only group for dynamic users.
REVOKE CONNECT ON DATABASE vault FROM PUBLIC;
CREATE TABLE public.example_messages (id integer PRIMARY KEY, message text NOT NULL);
INSERT INTO public.example_messages VALUES (1, 'Hello from PostgreSQL');

CREATE ROLE example_reader NOLOGIN;
GRANT CONNECT ON DATABASE vault TO example_reader;
GRANT USAGE ON SCHEMA public TO example_reader;
GRANT SELECT ON TABLE public.example_messages TO example_reader;

-- Vault needs to create, renew, and drop its own login roles and grant them
-- membership in example_reader. The provisioning user is not a superuser.
CREATE ROLE vault_provisioner LOGIN CREATEROLE NOINHERIT PASSWORD 'vault-provisioner-password';
GRANT CONNECT ON DATABASE vault TO vault_provisioner;
GRANT example_reader TO vault_provisioner WITH ADMIN OPTION;
