#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
source /opt/dtk/env.sh
export IN_FBCODE_TORCHCODEC=1
python -m pip install 'pytest>=8.2,<9' 'pytest-asyncio>=0.24,<1' 'pluggy>=1.5,<2' pillow
mkdir -p log
status=0
for name in decoders encoders frame_dataclasses logging metadata ops policy samplers version transform_ops; do
  echo "Running test_${name}.py"
  result=0
  python -m pytest "test/test_${name}.py" -vs \
    --junitxml="log/test_${name}.xml" >"log/test_${name}.log" 2>&1 || result=$?
  [[ "$result" -eq 0 ]] || status=1
  if [[ -s "log/test_${name}.xml" ]]; then
    python - "log/test_${name}.xml" <<'PY'
import sys
import xml.etree.ElementTree as ET

root = ET.parse(sys.argv[1]).getroot()
cases = list(root.iter("testcase"))
failures = [(case, case.find("failure")) for case in cases if case.find("failure") is not None]
errors = [(case, case.find("error")) for case in cases if case.find("error") is not None]
skipped = sum(case.find("skipped") is not None for case in cases)
print(f"{sys.argv[1]}: {len(cases) - len(failures) - len(errors) - skipped} passed, "
      f"{len(failures)} failed, {len(errors)} errors, {skipped} skipped")
for case, issue in (failures + errors)[:3]:
    message = (issue.get("message") or "").splitlines()[0][:180]
    print(f"  {case.get('classname', '')}.{case.get('name', '')}: {message}")
remaining = len(failures) + len(errors) - 3
if remaining > 0:
    print(f"  ... {remaining} more failures/errors; see the uploaded log and XML")
PY
  else
    echo "test_${name}.py: no XML report (pytest exit $result); last 10 log lines:"
    tail -n 10 "log/test_${name}.log"
  fi
done
echo "Test exit status: $status (see log/*.log and log/*.xml)"
exit "$status"
