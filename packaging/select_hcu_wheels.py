#!/usr/bin/env python3
"""Select the newest compatible dated HCU wheels from the internal indexes."""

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


if sys.version_info[:2] != (3, 10):
    raise SystemExit("HCU wheels require Python 3.10")

projects = {
    "torch": r"torch-2\.12\.0\+dtk2604\.(\d{10})\.",
    "triton": r"triton-3\.7\.0\+dtk2604\.torch2120\.(\d{10})\.",
    "flash-attn": r"flash_attn-2\.8\.4\+dtk2604\.torch2120\.(\d{10})\.",
    "torchvision": r"torchvision-0\.27\.0\+dtk2604\.torch2120\.(\d{10})\.",
}

for project, pattern in projects.items():
    candidates = []
    for base in sys.argv[1:]:
        page = urljoin(base.rstrip("/") + "/", project + "/")
        parser = Links()
        try:
            with urlopen(Request(page, headers={"User-Agent": "pip/26"}), timeout=30) as response:
                parser.feed(response.read().decode())
        except OSError as exc:
            print(f"Cannot read {page}: {exc}", file=sys.stderr)
            continue
        for href in parser.hrefs:
            url = urljoin(page, href)
            filename = unquote(urlsplit(url).path.rsplit("/", 1)[-1])
            if not filename.endswith(".whl") or "-cp310-cp310-manylinux_" not in filename:
                continue
            match = re.match(pattern, filename)
            if match:
                candidates.append((match.group(1), filename, url))
    if not candidates:
        raise SystemExit(f"No compatible {project} wheel in the configured DTK 2604 indexes")
    _, filename, url = max(candidates)
    print(f"Selected {filename}", file=sys.stderr)
    print(url)
