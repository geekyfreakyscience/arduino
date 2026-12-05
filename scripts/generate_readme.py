from pathlib import Path
import re

ROOT = Path(__file__).resolve().parent.parent
README = ROOT / "README.md"

START = "<!-- PROJECTS:START -->"
END = "<!-- PROJECTS:END -->"

YOUTUBE_RE = re.compile(
    r"https?://(?:www\.|m\.)?"
    r"(?:"
    r"youtube\.com/(?:watch\?[^\s)>\]]+|embed/[\w-]+|shorts/[\w-]+|live/[\w-]+)"
    r"|youtu\.be/[\w-]+(?:\?[^\s)>\]]*)?"
    r")",
    re.IGNORECASE,
)


def find_video_url(content: str):
    lines = content.splitlines()

    # 1. Строки, где упоминается video / youtube
    for line in lines:
        low = line.lower()
        if "video" in low or "youtube" in low:
            m = YOUTUBE_RE.search(line)
            if m:
                return m.group(0)

    # 2. Блок под заголовком вида "## ... YouTube ..." (до следующего заголовка)
    in_block = False
    for line in lines:
        if re.match(r"^#{1,6}\s", line):
            in_block = "youtube" in line.lower() or "video" in line.lower()
            continue
        if in_block:
            m = YOUTUBE_RE.search(line)
            if m:
                return m.group(0)

    # 3. Любая YouTube-ссылка в файле
    m = YOUTUBE_RE.search(content)
    return m.group(0) if m else None


projects = []

for folder in sorted(ROOT.iterdir()):
    if not folder.is_dir():
        continue

    if not re.match(r"^\d{3}-", folder.name):
        continue

    project_readme = folder / "README.md"

    if not project_readme.exists():
        continue

    content = project_readme.read_text(encoding="utf-8-sig")

    title_match = re.search(r"^#\s+(.+)$", content, re.MULTILINE)
    title = title_match.group(1).strip() if title_match else folder.name
    title = title.replace("|", "\\|")  # не ломаем таблицу

    folder_link = f"./{folder.name}/"

    video_url = find_video_url(content)

    if video_url:
        video_link = f"[Watch video]({video_url})"
    else:
        video_link = "—"
        print(f"::warning::No video found in {folder.name}")

    projects.append(
        f"| {folder.name[:3]} | "
        f"[{title}]({folder_link}) | {video_link} |"
    )

table = "\n".join([
    "| # | Project | YouTube Video |",
    "|---|---|---|",
    *projects,
])

readme = README.read_text(encoding="utf-8")

if START not in readme or END not in readme:
    raise ValueError("README markers not found!")

before, rest = readme.split(START, 1)
_, after = rest.split(END, 1)

updated = before + START + "\n" + table + "\n" + END + after

README.write_text(updated, encoding="utf-8")

print(f"README updated: {len(projects)} projects found.")
