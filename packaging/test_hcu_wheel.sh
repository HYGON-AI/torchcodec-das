#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
source /opt/dtk/env.sh
export IN_FBCODE_TORCHCODEC=1
python -m pip install 'pytest>=8.2,<9' 'pytest-asyncio>=0.24,<1' 'pluggy>=1.5,<2' pillow
mkdir -p log
status=0
for name in decoders encoders frame_dataclasses logging metadata ops policy samplers version transform_ops; do
  python -m pytest "test/test_${name}.py" -vs \
    --junitxml="log/test_${name}.xml" >"log/test_${name}.log" 2>&1 || status=1
done
echo "Test exit status: $status (see log/*.log and log/*.xml)"
exit "$status"
