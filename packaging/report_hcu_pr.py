#!/usr/bin/env python3
"""Report completed HCU PR runs without executing PR code or artifacts."""

import io
import json
import os
import re
import urllib.error
import urllib.parse
import urllib.request
import xml.etree.ElementTree as ET
import zipfile


repo = os.environ["GITHUB_REPOSITORY"]
token = os.environ["GITHUB_TOKEN"]
api_root = f"https://api.github.com/repos/{repo}"
marker = "<!-- hcu-pr-test-report -->"


def api(path, method="GET", payload=None):
    data = json.dumps(payload).encode() if payload is not None else None
    request = urllib.request.Request(
        api_root + path,
        data=data,
        method=method,
        headers={
            "Authorization": f"Bearer {token}",
            "Accept": "application/vnd.github+json",
            "Content-Type": "application/json",
            "User-Agent": "hcu-pr-report",
        },
    )
    with urllib.request.urlopen(request, timeout=30) as response:
        return json.load(response)


class NoRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, *_args, **_kwargs):
        return None


def artifact_xml(artifact):
    request = urllib.request.Request(
        artifact["archive_download_url"],
        headers={"Authorization": f"Bearer {token}", "User-Agent": "hcu-pr-report"},
    )
    try:
        urllib.request.build_opener(NoRedirect()).open(request, timeout=30)
    except urllib.error.HTTPError as error:
        if error.code != 302:
            raise
        download_url = error.headers["Location"]
    else:
        raise RuntimeError("Expected artifact download redirect")
    with urllib.request.urlopen(download_url, timeout=60) as response:
        archive = response.read(10 * 1024 * 1024 + 1)
    if len(archive) > 10 * 1024 * 1024:
        raise RuntimeError("Test report artifact exceeds 10 MiB")
    counts = [0, 0, 0, 0]
    xml_files = 0
    with zipfile.ZipFile(io.BytesIO(archive)) as files:
        for item in files.infolist():
            if not item.filename.endswith(".xml"):
                continue
            if item.file_size > 2 * 1024 * 1024 or xml_files >= 30:
                raise RuntimeError("Unexpected JUnit XML size or count")
            xml_files += 1
            for case in ET.fromstring(files.read(item)).iter("testcase"):
                index = (
                    1 if case.find("failure") is not None else
                    2 if case.find("error") is not None else
                    3 if case.find("skipped") is not None else 0
                )
                counts[index] += 1
    return counts if xml_files else None


with open(os.environ["GITHUB_EVENT_PATH"], encoding="utf-8") as event_file:
    run = json.load(event_file)["workflow_run"]
if run["event"] != "pull_request":
    raise SystemExit(0)
head_repo = run["head_repository"]["owner"]["login"]
head = urllib.parse.quote(f"{head_repo}:{run['head_branch']}")
pulls = api(f"/pulls?state=open&head={head}&per_page=100")
pull = next(
    (
        item for item in pulls
        if item["head"]["sha"] == run["head_sha"]
        and item["base"]["ref"] == "v0.15.0-dev"
    ),
    None,
)
if pull is None:
    print("No open PR with the current run head; skipping stale report")
    raise SystemExit(0)

jobs = api(f"/actions/runs/{run['id']}/jobs?per_page=100")["jobs"]
jobs = [job for job in jobs if re.fullmatch(r"dtk\d+-torch\d+", job["name"])]
if not jobs or all(job["conclusion"] == "skipped" for job in jobs):
    print("No HCU matrix jobs ran")
    raise SystemExit(0)
artifacts = api(f"/actions/runs/{run['id']}/artifacts?per_page=100")["artifacts"]
artifacts = {item["name"]: item for item in artifacts if not item["expired"]}
lines = [
    marker,
    "## HCU CI 测试汇总",
    "",
    f"提交 `{run['head_sha'][:7]}` · [完整运行报告]({run['html_url']})",
    "",
    "| 矩阵 / Job | 通过 | 失败 | 错误 | 跳过 | XML 和日志 |",
    "| --- | ---: | ---: | ---: | ---: | --- |",
]
for job in jobs:
    name = job["name"]
    artifact = artifacts.get(f"hcu-test-reports-{name}")
    counts = artifact_xml(artifact) if artifact else None
    values = " | ".join(map(str, counts)) if counts else "— | — | — | —"
    report = (
        f"[下载 artifact]({run['html_url']}/artifacts/{artifact['id']})"
        if artifact else "未生成"
    )
    lines.append(f"| [{name}]({job['html_url']}) ({job['conclusion']}) | {values} | {report} |")
body = "\n".join(lines) + "\n"

comments = api(f"/issues/{pull['number']}/comments?per_page=100")
previous = next(
    (
        item for item in comments
        if marker in item["body"] and item["user"]["login"] == "github-actions[bot]"
    ),
    None,
)
if previous:
    api(f"/issues/comments/{previous['id']}", "PATCH", {"body": body})
else:
    api(f"/issues/{pull['number']}/comments", "POST", {"body": body})
print(body)
