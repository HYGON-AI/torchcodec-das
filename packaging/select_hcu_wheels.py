#!/usr/bin/env python3
"""Select the newest dated wheels matching one HCU build matrix entry."""

import argparse
import re
import sys
from html.parser import HTMLParser
from urllib.parse import unquote, urljoin, urlsplit
from urllib.request import Request, urlopen


class Links(HTMLParser):
    def __init__(self):
        super().__init__()
        self.hrefs = []

    def handle_starttag(self, tag, attrs):
        if tag == "a":
            href = dict(attrs).get("href")
            if href:
                self.hrefs.append(href)


parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--dtk", required=True)
parser.add_argument("--python", required=True)
parser.add_argument("--torch", required=True)
parser.add_argument("--torchvision", required=True)
parser.add_argument("--triton", required=True)
parser.add_argument("--flash-attn", required=True)
parser.add_argument("--index", action="append", required=True)
args = parser.parse_args()

if f"cp{sys.version_info.major}{sys.version_info.minor}" != args.python:
    parser.error(f"Python {args.python} is required for this matrix entry")

torch_tag = "torch" + args.torch.replace(".", "")
projects = {
    "torch": ("torch", args.torch, ""),
    "triton": ("triton", args.triton, f".{torch_tag}"),
    "flash-attn": ("flash_attn", args.flash_attn, f".{torch_tag}"),
    "torchvision": ("torchvision", args.torchvision, f".{torch_tag}"),
}

for project, (wheel_name, version, suffix) in projects.items():
    local_prefix = (
        r"(?:das\.opt1\.)?"
        if project == "torchvision" and args.dtk == "dtk2610" and args.torch == "2.12.0"
        else ""
    )
    prefix = (
        re.escape(f"{wheel_name}-{version}+")
        + local_prefix
        + re.escape(f"{args.dtk}{suffix}.")
    )
    pattern = re.compile(rf"^{prefix}(\d{{10}})\.")
    candidates = []
    for base in args.index:
        page = urljoin(base.rstrip("/") + "/", project + "/")
        links = Links()
        try:
            request = Request(page, headers={"User-Agent": "pip/26"})
            with urlopen(request, timeout=30) as response:
                links.feed(response.read().decode())
        except OSError as exc:
            print(f"Cannot read {page}: {exc}", file=sys.stderr)
            continue
        for href in links.hrefs:
            url = urljoin(page, href)
            filename = unquote(urlsplit(url).path.rsplit("/", 1)[-1])
            if f"-{args.python}-{args.python}-manylinux_" not in filename:
                continue
            match = pattern.match(filename)
            if match and filename.endswith(".whl"):
                candidates.append((match.group(1), filename, url))
    if not candidates:
        raise SystemExit(
            f"No compatible {project} {version} wheel for {args.dtk}/{args.python}"
        )
    _, filename, url = max(candidates)
    print(f"Selected {filename}", file=sys.stderr)
    print(url)
