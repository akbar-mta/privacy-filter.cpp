#!/usr/bin/env bash
# Clone privacy-filter.cpp, check out a branch, download a GGUF model, and build.
# Usage (Colab cell):
#   !curl -fsSL https://raw.githubusercontent.com/akbar-mta/privacy-filter.cpp/feat/server-endpoint/scripts/colab_setup.sh | bash -s -- [branch] [model_repo] [model_file] [build] [preset] [target]
# Defaults match the feat/server-endpoint branch, the nemotron q8 model, and build
# the pf-server release target. Pass build=0 to skip the cmake step.
set -euo pipefail

REPO_URL="https://github.com/akbar-mta/privacy-filter.cpp"
BRANCH="${1:-feat/server-endpoint}"
MODEL_REPO="${2:-LocalAI-io/privacy-filter-nemotron-GGUF}"
MODEL_FILE="${3:-privacy-filter-nemotron-q8.gguf}"
BUILD="${4:-1}"
PRESET="${5:-release}"
TARGET="${6:-pf-server}"

cd /content
if [ ! -d privacy-filter.cpp ]; then
  git clone --recurse-submodules --branch "$BRANCH" "$REPO_URL"
else
  git -C privacy-filter.cpp fetch origin
  git -C privacy-filter.cpp checkout "$BRANCH"
  git -C privacy-filter.cpp submodule update --init --recursive
fi

cd privacy-filter.cpp
curl -fL -o "$MODEL_FILE" \
  "https://huggingface.co/${MODEL_REPO}/resolve/main/${MODEL_FILE}"

echo "Ready: /content/privacy-filter.cpp/${MODEL_FILE}"

if [ "$BUILD" = "1" ]; then
  cmake --preset "$PRESET"
  cmake --build --preset "$PRESET" --target "$TARGET"
  echo "Built: $TARGET ($PRESET)"
fi
