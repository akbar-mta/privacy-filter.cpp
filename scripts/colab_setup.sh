#!/usr/bin/env bash
# Clone privacy-filter.cpp, check out a branch, and download a GGUF model.
# Usage (Colab cell):
#   !curl -fsSL https://raw.githubusercontent.com/akbar-mta/privacy-filter.cpp/feat/server-endpoint/scripts/colab_setup.sh | bash -s -- [branch] [model_repo] [model_file]
# Defaults match the feat/server-endpoint branch and the nemotron q8 model.
set -euo pipefail

REPO_URL="https://github.com/akbar-mta/privacy-filter.cpp"
BRANCH="${1:-feat/server-endpoint}"
MODEL_REPO="${2:-LocalAI-io/privacy-filter-nemotron-GGUF}"
MODEL_FILE="${3:-privacy-filter-nemotron-q8.gguf}"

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
