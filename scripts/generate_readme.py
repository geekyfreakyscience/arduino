
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parent.parent
README = ROOT / "README.md"

START = "<!-- PROJECTS:START -->"
END = "<!-- PROJECTS:END -->"

projects = []

for folder in sorted(ROOT.iterdir()):
    if not folder.is_dir():
        continue

    if not re.match(r"^\d{3}-", folder.name):
        continue

    project_readme = folder / "README.md"

    if not project_readme.exists():
        continue

    content = project_readme.read_text(encoding="utf-8")

    title_match = re.search(
        r"^#\s+(.+)$", content, re.MULTILINE
    )

    video_match = re.search(
        r"^\*\*(?:YouTube )?Video:\*\*.*?\((https?://[^)\s]+)\)|"
        r"^\*\*(?:YouTube )?Video:\*\*\s*(https?://\S+)",
        content,
        re.MULTILINE
    )

    title = (
        title_match.group(1).strip()
        if title_match else folder.name
    )

    folder_link = f"./{folder.name}/"

    video_url = None

    if video_match:
        video_url = video_match.group(1) or video_match.group(2)
    
    video_link = (
        f"[Watch video]({video_url})"
        if video_url else "—"
    )

    projects.append(
        f"| {folder.name[:3]} | "
        f"[{title}]({folder_link}) | {video_link} |"
    )

table = "\n".join([
    "| # | Project | YouTube Video |",
    "|---|---|---|",
    *projects
])

readme = README.read_text(encoding="utf-8")

if START not in readme or END not in readme:
    raise ValueError("README markers not found!")

before, rest = readme.split(START, 1)
_, after = rest.split(END, 1)

updated = before + START + "\n" + table + "\n" + END + after

README.write_text(updated, encoding="utf-8")

print(f"README updated: {len(projects)} projects found.")
