# pf-server

REST API for `privacy-filter.cpp`. Loads a GGUF model once at startup and
exposes it over HTTP; see `../PRD.md` and `../SPEC.md` for the full design.

## Build

Built as part of the normal CMake configure (`PF_BUILD_SERVER=ON` by default):

    cmake --preset release
    cmake --build --preset release --target pf-server

## Run

    ./build/release/server/pf-server --model privacy-filter-nemotron-q8.gguf

### CLI arguments

| Flag | Default | Description |
|---|---|---|
| `--model` | *(required)* | Path to a GGUF model file |
| `--device` | `cpu` | `cpu`, `cuda`, `gpu`, or `vulkan` (optionally `:N` for the Nth GPU) |
| `--threads` | auto | CPU thread count |
| `--window` | `4096` | Max tokens per forward pass (`pf_set_window`) |
| `--threshold` | `0.5` | Minimum entity score to report |
| `--port` | `8000` | HTTP listen port |
| `--host` | `0.0.0.0` | HTTP listen address |

## API

### `GET /health`

    curl -s http://localhost:8000/health
    {"status":"ok"}

### `POST /classify`

    curl -s -X POST http://localhost:8000/classify \
      -H "Content-Type: application/json" \
      -d '{"text":"John Doe"}'

    {
      "inference_time_ms": 42,
      "tokens": 4,
      "speed_tokens_per_second": 95.2,
      "entities": [
        {"entity_group":"first_name","start":0,"end":4,"score":0.998,"text":"John"}
      ]
    }

### `POST /redact`

    curl -s -X POST http://localhost:8000/redact \
      -H "Content-Type: application/json" \
      -d '{"text":"John Doe john@gmail.com"}'

    {"inference_time_ms":45,"speed_bytes_per_second":488.9,"text":"<FIRST_NAME> <LAST_NAME> <EMAIL>"}

### Errors

Non-2xx responses use:

    {"error":{"code":"BAD_REQUEST","message":"..."}}

`BAD_REQUEST` (400) — malformed JSON or missing `text` field.
`MODEL_ERROR` (500) — inference failure.

## Docker

Run from the repo root (where `Dockerfile` lives):

    docker build -t pf-server .
    docker run --rm -p 8000:8000 -v /path/to/models:/models \
      pf-server --model /models/privacy-filter-nemotron-q8.gguf

## Example client

See `../examples/pf_server_client.py` for a minimal Python client.
