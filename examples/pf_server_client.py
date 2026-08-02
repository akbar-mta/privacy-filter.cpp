#!/usr/bin/env python3
"""Minimal pf-server client example.

    python examples/pf_server_client.py --base-url http://localhost:8000 --text "John Doe"
"""
import argparse
import json
import urllib.request


def post_json(url: str, payload: dict) -> dict:
    data = json.dumps(payload).encode("utf-8")
    req = urllib.request.Request(url, data=data, headers={"Content-Type": "application/json"})
    with urllib.request.urlopen(req) as resp:
        return json.loads(resp.read().decode("utf-8"))


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--base-url", default="http://localhost:8000")
    parser.add_argument("--text", required=True)
    args = parser.parse_args()

    result = post_json(f"{args.base_url}/classify", {"text": args.text})
    print("inference_time_ms:", result["inference_time_ms"])
    print("tokens:", result["tokens"])
    print("speed_tokens_per_second:", result["speed_tokens_per_second"])
    print("entities:", json.dumps(result["entities"], indent=2))

    redacted = post_json(f"{args.base_url}/redact", {"text": args.text})
    print("redacted:", redacted["text"])


if __name__ == "__main__":
    main()
