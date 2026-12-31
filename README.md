# Redis-style client and server in C++17

This project pairs an interactive command-line client with a small in-memory server. The client encodes commands using RESP2, sends them over TCP and displays the replies. The server starts a thread for each connection and shares strings, lists and hashes across clients.

The client lives in [Client/](Client/). The server implementation in [src/](src/) and [include/](include/) comes from [Cukowski/Redis-Server at c5cd5fd](https://github.com/Cukowski/Redis-Server/tree/c5cd5fd63d3ba21c151a0a7049db85f91c3c6794).

> **Use a trusted development environment.** The server listens on all IPv4 interfaces and has no authentication. Keep the port private.

## Quick start

On Ubuntu, Debian or Ubuntu under WSL, install the build tools, GNU Readline and Python 3 for the integration tests.

```bash
sudo apt update
sudo apt install git build-essential libreadline-dev python3
git clone https://github.com/BitByte009/redis.git
cd redis
make run-server
```

Leave the server running. In a second terminal, open the same `redis` directory and start the client.

```bash
make run-client
```

Both targets build the required program and use port `6381`. To use another port, run `make run-server PORT=6382` and `make run-client PORT=6382`.

## Try it

Enter these commands at the client prompt.

```text
PING
SET name Ada
GET name
RPUSH fruit apple mango
LGET fruit
HSET user:1 city Delhi
HGET user:1 city
quit
```

On a fresh database, `PING` returns `PONG`, `GET name` returns `Ada` and `LGET fruit` prints `apple` and `mango` on separate lines. After leaving the prompt, try a single request from the shell while the server is still running.

```bash
./bin/my_redis_cli -h 127.0.0.1 -p 6381 GET name
```

## Data and shutdown

`make run-server` starts the server in `data/`. It loads `data/dump.my_rdb` if present and saves to the same file every five minutes and on Ctrl+C. Use a separate data directory for each server instance.

Type `quit` in the client, then press Ctrl+C in the server terminal. Check for the database dump message. Make may print `Error 2` because the signal handler exits with code 2. The text snapshot splits fields at whitespace and loses expiry deadlines. Use single-word values when testing restarts.

## Command support

- General commands include `PING`, `ECHO` and `FLUSHALL`. The last one clears the database.
- Keys and strings support `SET`, `GET`, `KEYS`, `TYPE`, `DEL`, `UNLINK`, `EXPIRE` and `RENAME`.
- Lists support `LGET`, `LLEN`, `LPUSH`, `RPUSH`, `LPOP`, `RPOP`, `LREM`, `LINDEX` and `LSET`.
- Hashes support `HSET`, `HGET`, `HEXISTS`, `HDEL`, `HGETALL`, `HKEYS`, `HVALS`, `HLEN` and `HMSET`. Use HMSET for multiple fields.

Some CLI help examples require a different Redis server. Use LGET for an entire list. This server lacks LRANGE, Pub/Sub, transactions, sets, sorted sets, INCR, TTL and SAVE. It treats one short socket read as one command, so use small commands one at a time. DEL and UNLINK remove a matching key but return zero in this revision.

## Tests

```bash
make test
```

This builds both programs and runs [the integration tests](tests/integration.py) with a temporary data directory and automatically selected ports. The tests check client replies, strings, lists, hashes and recovery after a restart. `bash test_all.sh` runs the same checks.
