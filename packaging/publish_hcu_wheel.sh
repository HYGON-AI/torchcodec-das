#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
: "${NIGHTLY_PASSWORD:?Set NIGHTLY_PASSWORD from a GitHub secret}"
: "${HCU_DTK:?Set HCU_DTK from the CI matrix}"
git config --global --add safe.directory "$PWD"
git_commit="$(git rev-parse --short=6 HEAD)"
python -m pip install 'http://10.16.1.201:9929/open/deps/+f/8d3/9c3c45ccd27f7/CIUpload-0.5.10-py3-none-any.whl#sha256=8d39c3c45ccd27f706cc89e371205584d949553dba1490892d5c81c13b746af2'
wheel=(manylinux/torchcodec-*.whl)
[[ ${#wheel[@]} -eq 1 && -f ${wheel[0]} ]] || { echo 'Expected one repaired wheel' >&2; exit 1; }
torch_version="$(python -c 'import torch; print(torch.__version__.split("+")[0])')"
mkdir -p publish
CIUpload REPAIR --dtk_version "$HCU_DTK" --torch_version "$torch_version" \
  --git_commit "$git_commit" --outputdir publish -f "${wheel[0]}"
repaired=(publish/torchcodec-*.whl)
[[ ${#repaired[@]} -eq 1 && -f ${repaired[0]} ]] || { echo 'Expected one DAS repaired wheel' >&2; exit 1; }
CIUpload NIGHTLY --devpi_url http://10.16.1.201:9929 \
  --dtk_version "$HCU_DTK" --password "$NIGHTLY_PASSWORD" --record -f "${repaired[0]}"
