# unofficial unbound multiarch docker image

[![Docker Pulls](https://img.shields.io/docker/pulls/klutchell/unbound.svg?style=flat-square)](https://hub.docker.com/r/klutchell/unbound)
[![Docker Stars](https://img.shields.io/docker/stars/klutchell/unbound.svg?style=flat-square)](https://hub.docker.com/r/klutchell/unbound)

[Unbound](https://unbound.net/) is a validating, recursive, and caching DNS
resolver.

Note that this image is
[distroless](https://github.com/GoogleContainerTools/distroless)!

> "Distroless" images contain only your application and its runtime
> dependencies. They do not contain package managers, shells or any other
> programs you would expect to find in a standard Linux distribution.

## Usage/Examples

Run a recursive dns server on host port 53 with the default configuration.

```bash
docker run --name unbound \
  -p 53:53/tcp -p 53:53/udp \
  klutchell/unbound
```

Optionally mount
[custom configuration](https://unbound.docs.nlnetlabs.nl/en/latest/manpages/unbound.conf.html)
from a host directory. Files must be readable by user/group `101:102` or world.

```bash
docker run --name unbound \
  -p 53:53/tcp -p 53:53/udp \
  -v /path/to/config:/etc/unbound/custom.conf.d \
  klutchell/unbound
```

### Optional: Enable CacheDB Module with Valkey (Redis-compatible) backend

The cache DB module was compiled into daemon, but is disabled by default. To
enable this module, follow this steps:

- You will need a Redis-protocol-compatible backend (e.g. Redis or Valkey)
  running and reachable from the Unbound container; see
  [examples/redis](https://github.com/klutchell/unbound-docker/tree/main/examples/redis)
  for a full docker-compose example;
- Create a `cachedb.conf` under your custom configuration directory `/path/to/config/custom.conf.d`;
- Add a `server` directive with module configuration to enable `cachedb` module;
- Add a `cachedb` directive with Valkey (Redis-compatible) credentials;

```bash
server:
  module-config: "validator cachedb iterator"
cachedb:
  backend: "redis"
  redis-server-host: valkey
  redis-server-port: 6379
  redis-expire-records: yes
```

Files must be readable by user/group `101:102` or world.

### Optional: Log queries with dnstap

Unbound can stream queries and responses to a
[dnstap](https://dnstap.info/) collector. Copy
[dnstap.conf.example](https://github.com/klutchell/unbound-docker/blob/main/rootfs_overlay/etc/unbound/custom.conf.d/dnstap.conf.example)
to `dnstap.conf` in your custom configuration directory, set `dnstap-ip` to the
address of your collector and restart.

### Optional: Reload configuration without restarting

Unbound reloads its configuration on `SIGHUP`.

```bash
docker kill -s HUP unbound
```

To use `unbound-control` instead, copy
[remote-control.conf.example](https://github.com/klutchell/unbound-docker/blob/main/rootfs_overlay/etc/unbound/custom.conf.d/remote-control.conf.example)
to `remote-control.conf` in your custom configuration directory and restart
once. `fast_reload` keeps the cache, while `reload` flushes it.

```bash
docker exec unbound unbound-control fast_reload
```

Examples of docker-compose usage can be found in [examples](https://github.com/klutchell/unbound-docker/tree/main/examples).

## License

This software is licensed under the [BSD 3-Clause License](https://github.com/klutchell/unbound-docker/blob/main/LICENSE.md).

Original software is by NLnet Labs: <https://unbound.net>
