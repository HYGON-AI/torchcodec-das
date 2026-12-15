#!/usr/bin/env python3
"""Write a bounded GitHub Actions summary from pytest JUnit XML files."""

import os
import sys
import xml.etree.ElementTree as ET
from pathlib import Path


label = sys.argv[1]
reports = sorted(Path("log").glob("test_*.xml"))
lines = [
    f"## {label} test results",
    "",
    "| Module | Passed | Failed | Errors | Skipped |",
    "| --- | ---: | ---: | ---: | ---: |",
]
totals = [0, 0, 0, 0]
failures = []
for report in reports:
    cases = list(ET.parse(report).getroot().iter("testcase"))
    failed = [case for case in cases if case.find("failure") is not None]
    errors = [case for case in cases if case.find("error") is not None]
    skipped = [case for case in cases if case.find("skipped") is not None]
    counts = (
        len(cases) - len(failed) - len(errors) - len(skipped),
        len(failed),
        len(errors),
        len(skipped),
    )
    totals = [a + b for a, b in zip(totals, counts)]
    lines.append(
        f"| {report.stem} | {counts[0]} | {counts[1]} | {counts[2]} | {counts[3]} |"
    )
    for case in failed + errors:
        failures.append(f"`{case.get('classname', '')}.{case.get('name', '')}`")
total_cells = " | ".join(f"**{value}**" for value in totals)
lines.append(f"| **Total** | {total_cells} |")
if reports:
    print(
        f"::notice title={label} test results::"
        f"{totals[0]} passed, {totals[1]} failed, "
        f"{totals[2]} errors, {totals[3]} skipped. "
        "See this step for module counts and the test report artifact for XML/logs."
    )
else:
    print(f"::warning title={label} test results::No JUnit XML reports were generated.")
if not reports:
    lines.append("\nNo XML reports were generated; check the build or test step.")
elif failures:
    lines.append("\nFirst failures: " + ", ".join(failures[:3]))
lines.append("\nFull logs and XML are in the test report artifact.")
summary = "\n".join(lines) + "\n"
print(summary)
if os.environ.get("GITHUB_STEP_SUMMARY"):
    with open(os.environ["GITHUB_STEP_SUMMARY"], "a", encoding="utf-8") as output:
        output.write(summary)
